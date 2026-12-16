[CmdletBinding()]
param(
    [ValidateSet('Quick', 'Release')][string]$Mode = 'Quick',
    [ValidatePattern('^[A-Za-z0-9-]+$')][string]$ProfileScene = 'recall-grid',
    [ValidatePattern('^[A-Za-z0-9-]+$')][string]$ScreenshotScene,
    [string]$PackageName,
    [string]$OutputDirectory,
    [switch]$CaptureHud,
    [switch]$CaptureLighting,
    [switch]$PerformanceBudget,
    [switch]$PackageOnly
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$timer = [Diagnostics.Stopwatch]::StartNew()
if ($PackageOnly -and (!$PackageName -or $PerformanceBudget -or $CaptureHud -or $CaptureLighting -or $ScreenshotScene)) {
    throw 'PackageOnly requires a package name and cannot be combined with verification captures or performance gates.'
}
if ($PackageName) {
    if ($PackageName.IndexOfAny([IO.Path]::GetInvalidFileNameChars()) -ge 0 -or
        $PackageName -ne $PackageName.Trim().TrimEnd('.') -or $PackageName -in @('.', '..')) {
        throw 'Use a plain release filename without spaces or dots at the end.'
    }
    $Mode = 'Release'
}
if ($PerformanceBudget) { $Mode = 'Release' }
& (Join-Path $root 'build.ps1')
$runName = '{0}-{1}' -f [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss.fff'), $PID
$checksRoot = Join-Path $root '.build\checks'
$run = Join-Path $checksRoot $runName
[void][IO.Directory]::CreateDirectory($run)
$tested = Join-Path $run 'SilentDrift.exe'
try {
    [IO.File]::Copy((Join-Path $root 'SilentDrift.exe'), $tested)
    if (!$PackageOnly) {
    Write-Output "Reports: $run"

    function Start-Verification([string]$flag, [string]$report, [string[]]$details) {
        $arguments = @($flag, $report)
        if ($details) { $arguments += $details }
        $process = Start-Process -FilePath $tested -WorkingDirectory $run -ArgumentList $arguments -WindowStyle Hidden -PassThru
        [pscustomobject]@{ Process = $process; Flag = $flag; Report = $report }
    }

    function Finish-Verification($job) {
        $job.Process.WaitForExit()
        $exitCode = $job.Process.ExitCode
        $job.Process.Dispose()
        if ($exitCode -ne 0) {
            $detail = Join-Path $run "$($job.Report).error.txt"
            if ([IO.File]::Exists($detail)) { Write-Warning ([IO.File]::ReadAllText($detail)) }
            throw "$($job.Flag) exited with code $exitCode"
        }
        if (![IO.File]::Exists((Join-Path $run $job.Report))) { throw "Missing report: $($job.Report)" }
        Write-Output "Passed: $($job.Flag)"
    }

    function Measure-PerformanceScene([string]$scene, [string]$report) {
        $raw = [IO.File]::ReadAllText((Join-Path $run $report))
        $lines = $raw -split '\r?\n'
        $fps = [regex]::Match($raw, '(?m)^average fps:\s*([0-9.]+)[ \t]*\r?$')
        $p95 = [regex]::Match($raw, '(?m)^95th percentile frame ms:\s*([0-9.]+)[ \t]*\r?$')
        if ($lines[0] -match 'WARP|software|Basic Render Driver' -or
            $lines[1] -notlike "1920x1080 / $scene / *" -or !$fps.Success -or !$p95.Success) {
            throw "Failed: Missing hardware 1080p frame data for '$scene' in '$report'."
        }
        $culture = [Globalization.CultureInfo]::InvariantCulture
        [pscustomobject]@{
            Scene = $scene
            Adapter = $lines[0]
            AverageFps = [double]::Parse($fps.Groups[1].Value, $culture)
            P95FrameMs = [double]::Parse($p95.Groups[1].Value, $culture)
            Report = $report
        }
    }

    function Confirm-PerformanceBudget {
        $minFps = 90.0
        $maxP95 = 12.0
        $scenes = @('ship-gangway', 'vista', 'dawn-scan', 'climax', 'arrival-clock', $ProfileScene) |
            Select-Object -Unique
        $samples = foreach ($scene in $scenes) {
            if ($scene -eq $ProfileScene) {
                Measure-PerformanceScene $scene '1080.txt'
            } else {
                $report = "1080-$scene.txt"
                Finish-Verification (Start-Verification '--profile' $report @($scene, '1080')) | Write-Host
                Measure-PerformanceScene $scene $report
            }
        }
        $lowestFps = $samples | Sort-Object AverageFps | Select-Object -First 1
        $highestP95 = $samples | Sort-Object P95FrameMs -Descending | Select-Object -First 1
        $belowBudget = @($samples | Where-Object { $_.AverageFps -lt $minFps -or $_.P95FrameMs -gt $maxP95 })
        $budgetPath = Join-Path $run 'performance-budget.json'
        $summary = [pscustomobject]@{
            Resolution = '1920x1080'
            MinimumAverageFps = $minFps
            MaximumP95FrameMs = $maxP95
            LowestAverageFps = $lowestFps
            HighestP95FrameMs = $highestP95
            Samples = $samples
            BelowBudget = $belowBudget
        }
        [IO.File]::WriteAllText($budgetPath, ($summary | ConvertTo-Json -Depth 4))
        Write-Output "1080p performance budget: lowest average $($lowestFps.AverageFps) fps ($($lowestFps.Scene)); highest P95 $($highestP95.P95FrameMs) ms ($($highestP95.Scene))."
        if ($belowBudget.Count) {
            $details = $belowBudget | ForEach-Object { "$($_.Scene) ($($_.AverageFps) fps, P95 $($_.P95FrameMs) ms)" }
            throw ('Failed: 1080p performance budget: ' + ($details -join ', '))
        }
    }

    $checks = @()
    $failures = @()
    try {
        $checks += Start-Verification '--self-test' 'logic.txt'
        $checks += Start-Verification '--asset-test' 'assets.txt'
        $checks += Start-Verification '--score-test' 'score.txt'
        $checks += Start-Verification '--window-test' 'window.txt'
        if ($Mode -eq 'Release') { $checks += Start-Verification '--window-test-warp' 'window-warp.txt' }
    } finally {
        foreach ($check in $checks) {
            try { Finish-Verification $check }
            catch { $failures += $_.Exception.Message }
        }
    }
    if ($failures.Count) { throw ($failures -join [Environment]::NewLine) }
    $logicPath = Join-Path $run 'logic.txt'
    Write-Output "$([IO.File]::ReadAllLines($logicPath).Length) logic checks."
    if ($Mode -eq 'Release') {
        # Hardware timings run after the parallel checks and one at a time.
        Finish-Verification (Start-Verification '--profile' '1080.txt' @($ProfileScene, '1080'))
        Finish-Verification (Start-Verification '--profile' '1440.txt' @($ProfileScene, '1440'))
        Finish-Verification (Start-Verification '--profile-warp' '720-warp.txt' @($ProfileScene, '720'))
        foreach ($report in '1080.txt', '1440.txt', '720-warp.txt') {
            Write-Output ([IO.File]::ReadAllText((Join-Path $run $report)).TrimEnd())
        }
        if ($PerformanceBudget) { Confirm-PerformanceBudget }
    }
    if ($ScreenshotScene) {
        Finish-Verification (Start-Verification '--render' 'preview.png' @($ScreenshotScene))
    }
    if ($CaptureHud) {
        foreach ($scene in 'hud-explore', 'hud-mechanism', 'hud-escort', 'hud-boss', 'hud-boss-gray', 'hud-sweep-gray') {
            Finish-Verification (Start-Verification '--render' "$scene.png" @($scene))
        }
    }
    if ($CaptureLighting) {
        foreach ($scene in 'ship-order', 'hud-boss', 'hud-explore', 'cast-scale') {
            Finish-Verification (Start-Verification '--render' "lighting-$scene.png" @($scene))
        }
    }

    }

    if ($PackageName) {
        function Hash-File([string]$path) {
            $algorithm = [Security.Cryptography.SHA256]::Create()
            $stream = [IO.File]::OpenRead($path)
            try { [BitConverter]::ToString($algorithm.ComputeHash($stream)).Replace('-', '') }
            finally { $stream.Dispose(); $algorithm.Dispose() }
        }
        $testedHash = Hash-File $tested
        if (!$PackageOnly) {
            & (Join-Path $root 'build.ps1')
            if ((Hash-File (Join-Path $root 'SilentDrift.exe')) -ne $testedHash) {
                throw 'Build inputs changed during verification. Run the release check again.'
            }
        }
        if (!$OutputDirectory) {
            $parent = [IO.Directory]::GetParent($root)
            $OutputDirectory = if ($parent.Name -eq 'work') { Join-Path $parent.Parent.FullName 'outputs' }
                               else { Join-Path $root 'release' }
        }
        [void][IO.Directory]::CreateDirectory($OutputDirectory)
        Add-Type -AssemblyName System.IO.Compression
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $sourceZip = Join-Path $run 'source.zip'
        $archive = [IO.Compression.ZipFile]::Open($sourceZip, 'Create')
        $sourceFiles = @(Get-ChildItem -LiteralPath $root -File | Where-Object {
            $_.Extension -in @('.cpp', '.h', '.inc', '.cmd', '.ps1', '.cjs', '.md')
        })
        foreach ($path in 'expedition-art', 'finale-art', 'tide-art') {
            $directory = Join-Path $root $path
            if (Test-Path -LiteralPath $directory -PathType Container) {
                $sourceFiles += Get-ChildItem -LiteralPath $directory -File -Recurse | Where-Object {
                    $_.Extension -in @('.png', '.jpg', '.webp')
                }
            }
        }
        try {
            foreach ($source in $sourceFiles) {
                $entry = $source.FullName.Substring($root.Length + 1).Replace('\', '/')
                [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $source.FullName, $entry, 'Fastest')
            }
        } finally { $archive.Dispose() }
        $archive = [IO.Compression.ZipFile]::OpenRead($sourceZip)
        try {
            if ($archive.Entries.Count -ne $sourceFiles.Count -or !$archive.GetEntry('Assets.inc') -or
                !$archive.GetEntry('Main.cpp') -or !$archive.GetEntry('build.ps1')) {
                throw 'Packaged source manifest is incomplete.'
            }
        } finally { $archive.Dispose() }
        $published = Join-Path $OutputDirectory "$PackageName.exe"
        [IO.File]::Copy($tested, $published, $true)
        if ((Hash-File $published) -ne $testedHash) { throw 'Published executable differs from the staged copy.' }
        [IO.File]::Copy($sourceZip, (Join-Path $OutputDirectory "$PackageName-source.zip"), $true)
        [IO.File]::WriteAllText((Join-Path $OutputDirectory "$PackageName.sha256"), "$testedHash  $PackageName.exe")
        Write-Output "Packaged: $published"
    }
} finally {
    [IO.File]::Delete($tested)
    [IO.File]::Delete((Join-Path $run 'source.zip'))
    $stage = Get-Item -LiteralPath $run -ErrorAction SilentlyContinue
    if ($stage -and $stage.Parent.FullName -eq [IO.Path]::GetFullPath($checksRoot) -and
        $stage.Name -eq $runName -and
        !($stage.Attributes -band [IO.FileAttributes]::ReparsePoint) -and
        @(Get-ChildItem -LiteralPath $run -Force).Count -eq 0) {
        try {
            [IO.Directory]::Delete($run, $false)
            if ($PackageOnly) { Write-Output 'Removed empty packaging workspace.' }
        } catch [IO.IOException] {
            Write-Warning "Could not remove empty staging directory: $run"
        }
    }
}
if ($PackageOnly) { Write-Output ('Packaging finished in {0:N2} s.' -f $timer.Elapsed.TotalSeconds) }
else { Write-Output ('Verification finished in {0:N2} s.' -f $timer.Elapsed.TotalSeconds) }
