[CmdletBinding()]
param([switch]$Rebuild, [switch]$Developer)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$cache = Join-Path $root '.build'
$exe = Join-Path $root 'SilentDrift.exe'
$statePath = Join-Path $cache 'state.json'
$timer = [Diagnostics.Stopwatch]::StartNew()
[void][IO.Directory]::CreateDirectory($cache)

function File-Key([string]$path) {
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing build input: $path" }
    $sha = [Security.Cryptography.SHA256]::Create()
    $stream = [IO.File]::OpenRead($path)
    try { [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '') }
    finally { $stream.Dispose(); $sha.Dispose() }
}

function Cache-Keys($properties) {
    $keys = @{}
    if ($null -ne $properties) {
        foreach ($property in $properties.PSObject.Properties) { $keys[$property.Name] = $property.Value }
    }
    return $keys
}

$fileKeys = @{}
function Source-Keys([string]$path, $included) {
    if (!$included.Add($path)) { return }
    if (!$fileKeys.ContainsKey($path)) { $fileKeys[$path] = File-Key $path }
    $fileKeys[$path]
    $source = [IO.File]::ReadAllText($path)
    foreach ($match in [regex]::Matches($source, '(?m)^\s*#\s*include\s+"([^"\r\n]+)"')) {
        $dependency = Join-Path ([IO.Path]::GetDirectoryName($path)) $match.Groups[1].Value
        Source-Keys ([IO.Path]::GetFullPath($dependency)) $included
    }
}

function Invoke-BuildTool([string]$name, [string[]]$arguments) {
    & $name @arguments
    if ($LASTEXITCODE -ne 0) { throw "$name exited with code $LASTEXITCODE" }
}

function Set-BuildEnvironment {
    if ((Get-Command cl.exe -ErrorAction SilentlyContinue) -and
        (Get-Command rc.exe -ErrorAction SilentlyContinue) -and
        (Get-Command link.exe -ErrorAction SilentlyContinue) -and
        (Get-Command cvtres.exe -ErrorAction SilentlyContinue)) { return }
    $environmentPath = Join-Path $cache 'toolchain.json'
    $toolchain = $null
    if (!$Rebuild -and [IO.File]::Exists($environmentPath)) {
        try { $toolchain = [IO.File]::ReadAllText($environmentPath) | ConvertFrom-Json }
        catch { $toolchain = $null }
    }
    if ($toolchain -and
        @(($toolchain.Tools | Where-Object { ![IO.File]::Exists($_) })).Count -eq 0 -and
        @(($toolchain.LIB -split ';' | Where-Object { $_ -and ![IO.Directory]::Exists($_) })).Count -eq 0) {
        foreach ($name in 'INCLUDE', 'LIB', 'LIBPATH') {
            [Environment]::SetEnvironmentVariable($name, $toolchain.$name, 'Process')
        }
        $folders = ($toolchain.Tools | ForEach-Object { [IO.Path]::GetDirectoryName($_) } | Select-Object -Unique) -join ';'
        $env:Path = "$folders;$env:Path"
        return
    }
    $environment = & (Join-Path $root 'build.cmd') '--msvc-environment'
    if ($LASTEXITCODE -ne 0) { throw 'Visual Studio C++ and Windows SDK tools are required.' }
    foreach ($line in $environment) {
        if ($line -match '^(Path|INCLUDE|LIB|LIBPATH)=(.*)$') {
            [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process')
        }
    }
    $paths = @(Get-Command cl.exe, rc.exe, link.exe, cvtres.exe -CommandType Application | ForEach-Object Source)
    $toolchain = @{ Tools=$paths; INCLUDE=$env:INCLUDE; LIB=$env:LIB; LIBPATH=$env:LIBPATH } | ConvertTo-Json
    [IO.File]::WriteAllText($environmentPath, $toolchain)
}

function Write-ResourcePack($pack, [string]$sourcePath) {
    $source = [IO.File]::ReadAllText($sourcePath)
    $startPattern = '(?m)^inline const char\* const ([A-Za-z]\w*)\[\]\s*=\s*\{'
    $declarations = @{}
    foreach ($match in [regex]::Matches($source, $startPattern)) {
        $start = $match.Index + $match.Length
        $end = $source.IndexOf('nullptr};', $start, [StringComparison]::Ordinal)
        if ($end -lt 0) { throw "Missing asset terminator for $($match.Groups[1].Value)" }
        $declarations[$match.Groups[1].Value] = @($start, ($end - $start))
    }
    if ($declarations.Count -ne $pack.Group.Count) {
        throw "The asset registry and $($pack.Name).h have different entry counts."
    }
    $resourceLines = foreach ($asset in $pack.Group) {
        $location = $declarations[$asset.Symbol]
        if ($null -eq $location) { throw "Missing declaration for $($asset.Symbol) in $($pack.Name).h" }
        $payload = $source.Substring($location[0], $location[1]).Replace('"', '').Replace(',', '')
        $raw = [Convert]::FromBase64String($payload)
        if ($raw.Length -eq 0) { throw "Empty asset: $($asset.Symbol)" }
        $filename = "asset-$($asset.Id).bin"
        [IO.File]::WriteAllBytes((Join-Path $cache $filename), $raw)
        '{0} RCDATA "{1}"' -f $asset.Id, $filename
    }
    [IO.File]::WriteAllLines((Join-Path $cache "$($pack.Name).rc"), [string[]]$resourceLines)
    Push-Location $cache
    try {
        Invoke-BuildTool 'rc.exe' @('/nologo', '/fo', "$($pack.Name).res", "$($pack.Name).rc")
    } finally { Pop-Location }
}

$lock = [IO.File]::Open((Join-Path $cache 'build.lock'), 'OpenOrCreate', 'ReadWrite', 'None')
try {
    $previous = $null
    if (!$Rebuild -and (Test-Path -LiteralPath $statePath)) {
        try { $previous = [IO.File]::ReadAllText($statePath) | ConvertFrom-Json }
        catch { Write-Output 'Rebuilding an unreadable cache.' }
    }
    $priorPacks = Cache-Keys $previous.Packs
    $priorSources = Cache-Keys $previous.Sources
    $registryPath = Join-Path $root 'Assets.inc'
    $registry = foreach ($line in [IO.File]::ReadAllLines($registryPath)) {
        if ($line -match '^\s*(?://.*)?$') { continue }
        if ($line -notmatch '^(PICTURE|SCORE|MOVIE|PCM)\((\w+),\s*(\w+),\s*(\d+)\)$') {
            throw "Invalid asset registry line: $line"
        }
        $prefix = if ($Matches[1] -eq 'PICTURE') { 'art' } elseif ($Matches[1] -eq 'MOVIE') { 'movie' } elseif ($Matches[1] -eq 'PCM') { 'pcm' } else { 'score' }
        [pscustomobject]@{ Pack = $Matches[2]; Symbol = $prefix + $Matches[3]; Id = [int]$Matches[4] }
    }
    if (@($registry | Group-Object Id | Where-Object Count -ne 1).Count) {
        throw 'Windows resource IDs must be unique.'
    }
    $packs = @($registry | Group-Object Pack | Sort-Object Name)
    $scriptKey = (File-Key $PSCommandPath) + (File-Key (Join-Path $root 'build.cmd'))
    $packKeys = @{}
    $codeKeys = @{}
    $dirtyPacks = @()
    $dirtyCode = @()
    $resources = foreach ($pack in $packs) {
        $path = Join-Path $cache "$($pack.Name).res"
        $entries = ($pack.Group | ForEach-Object { "$($_.Id):$($_.Symbol)" }) -join ';'
        $key = $scriptKey + $entries + (File-Key (Join-Path $root "$($pack.Name).h"))
        $packKeys[$pack.Name] = $key
        if ($key -ne $priorPacks[$pack.Name] -or !(Test-Path -LiteralPath $path)) { $dirtyPacks += $pack }
        $path
    }
    $iconBuilder = Join-Path $root 'New-GameIcon.ps1'
    $iconResource = Join-Path $cache 'AppIcon.res'
    $packKeys['AppIcon'] = $scriptKey + (File-Key $iconBuilder)
    $dirtyIcon = $packKeys['AppIcon'] -ne $priorPacks['AppIcon'] -or !(Test-Path -LiteralPath $iconResource)
    $resources = @($resources) + $iconResource
    $developerKey = if ($Developer) { 'developer' } else { 'release' }
    $files = @(Get-ChildItem -LiteralPath $root -Filter '*.cpp' -File | Sort-Object Name)
    $objects = foreach ($file in $files) {
        $path = Join-Path $cache "$($file.BaseName).obj"
        $seen = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
        $key = $scriptKey + $developerKey + ((Source-Keys $file.FullName $seen) -join '')
        $codeKeys[$file.Name] = $key
        if ($key -ne $priorSources[$file.Name] -or !(Test-Path -LiteralPath $path)) { $dirtyCode += $file }
        $path
    }
    $existing = Get-Item -LiteralPath $exe -ErrorAction SilentlyContinue
    $resourceObject = Join-Path $cache 'resources.obj'
    $mergeResources = $dirtyIcon -or $dirtyPacks.Count -or ($packKeys.Count -ne $priorPacks.Count) -or ![IO.File]::Exists($resourceObject)
    if (!$dirtyPacks.Count -and !$dirtyCode.Count -and
        !$mergeResources -and
        $packKeys.Count -eq $priorPacks.Count -and $codeKeys.Count -eq $priorSources.Count -and
        $existing -and $existing.Length -eq $previous.ExeLength -and
        [string]$existing.LastWriteTimeUtc.Ticks -eq $previous.ExeTicks) {
        Write-Output ('Build cache hit in {0:N2} s.' -f $timer.Elapsed.TotalSeconds)
        return
    }
    Set-BuildEnvironment
    foreach ($pack in $dirtyPacks) {
        Write-Output "Resources: $($pack.Name)"
        Write-ResourcePack $pack (Join-Path $root "$($pack.Name).h")
    }
    if ($dirtyIcon) {
        Write-Output 'Resources: AppIcon'
        & $iconBuilder -Path (Join-Path $cache 'SilentDrift.ico')
        [IO.File]::WriteAllText((Join-Path $cache 'AppIcon.rc'), "100 ICON `"SilentDrift.ico`"`r`n")
        Push-Location $cache
        try { Invoke-BuildTool 'rc.exe' @('/nologo', '/fo', 'AppIcon.res', 'AppIcon.rc') }
        finally { Pop-Location }
    }
    if ($mergeResources) {
        Invoke-BuildTool 'cvtres.exe' (@('/nologo', '/machine:x64', "/out:$resourceObject") + $resources)
    }
    if ($dirtyCode.Count) {
        $defines = if ($Developer) { @('/DSILENTDRIFT_DEV_PREVIEWS') } else { @() }
        Push-Location $cache
        try {
            Invoke-BuildTool 'cl.exe' (@('/nologo', '/c', '/utf-8', '/std:c++20', '/EHsc', '/W4', '/WX',
                '/O2', '/bigobj', '/MT', '/DUNICODE', '/D_UNICODE', '/MP2') + $defines + @($dirtyCode | ForEach-Object FullName))
        } finally { Pop-Location }
    }
    $staged = Join-Path $cache 'linked.exe'
    $libraries = @('d3d11.lib', 'dxgi.lib', 'd3dcompiler.lib', 'd2d1.lib', 'dwrite.lib', 'windowscodecs.lib',
        'ole32.lib', 'user32.lib', 'gdi32.lib', 'shell32.lib', 'uuid.lib', 'winmm.lib',
        'mfplat.lib', 'mfreadwrite.lib', 'mfuuid.lib')
    Invoke-BuildTool 'link.exe' (@('/nologo', '/subsystem:windows', '/incremental:no', "/out:$staged", $resourceObject) + $objects + $libraries)
    if ($existing) { [IO.File]::Replace($staged, $exe, [NullString]::Value) } else { [IO.File]::Move($staged, $exe) }
    $built = Get-Item -LiteralPath $exe
    $state = @{
        Packs=$packKeys; Sources=$codeKeys; ExeLength=$built.Length; ExeTicks=[string]$built.LastWriteTimeUtc.Ticks
    } | ConvertTo-Json -Depth 4
    [IO.File]::WriteAllText($statePath, $state)
    Write-Output ('Built in {0:N2} s ({1} C++ file(s), {2} resource pack(s)).' -f
        $timer.Elapsed.TotalSeconds, $dirtyCode.Count, $dirtyPacks.Count)
} finally { $lock.Dispose() }
