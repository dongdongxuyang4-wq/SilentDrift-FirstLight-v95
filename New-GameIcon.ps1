[CmdletBinding()]
param([Parameter(Mandatory)][string]$Path)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

function New-IconFrame([int]$Size) {
    $bitmap = [Drawing.Bitmap]::new($Size, $Size, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $canvas = [Drawing.Graphics]::FromImage($bitmap)
    $night = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255, 20, 35, 63))
    $mint = [Drawing.Pen]::new([Drawing.Color]::FromArgb(255, 129, 227, 214), 8)
    $salt = [Drawing.Pen]::new([Drawing.Color]::FromArgb(255, 197, 239, 233), 4)
    $gold = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255, 255, 195, 113))
    $stream = [IO.MemoryStream]::new()
    $writer = [IO.BinaryWriter]::new($stream)
    try {
        $canvas.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
        $scale = [single]($Size / 128.0)
        $canvas.ScaleTransform($scale, $scale)
        $canvas.FillEllipse($night, 4, 4, 120, 120)
        $mint.StartCap = $mint.EndCap = [Drawing.Drawing2D.LineCap]::Round
        $salt.StartCap = $salt.EndCap = [Drawing.Drawing2D.LineCap]::Round
        $canvas.DrawArc($salt, 16, 16, 96, 96, 205, 240)
        $canvas.DrawBezier($mint, 23, 79, 48, 55, 72, 98, 105, 73)
        $canvas.DrawBezier($salt, 27, 92, 59, 72, 72, 111, 99, 88)
        [Drawing.PointF[]]$needle = @(
            [Drawing.PointF]::new(64, 25), [Drawing.PointF]::new(75, 45),
            [Drawing.PointF]::new(64, 66), [Drawing.PointF]::new(53, 45)
        )
        $canvas.FillPolygon($gold, $needle)
        $canvas.Dispose()
        $canvas = $null

        # An ICO DIB stores XOR color rows followed by a one-bit AND mask.
        $writer.Write([uint32]40)
        $writer.Write([int]$Size)
        $writer.Write([int]($Size * 2))
        $writer.Write([uint16]1)
        $writer.Write([uint16]32)
        for ($i = 0; $i -lt 6; $i++) { $writer.Write([uint32]0) }
        $pixelBytes = $Size * 4
        $maskStride = [int]([Math]::Ceiling($Size / 32.0) * 4)
        $mask = [byte[]]::new($maskStride * $Size)
        $row = [byte[]]::new($pixelBytes)
        $pixels = $bitmap.LockBits([Drawing.Rectangle]::new(0, 0, $Size, $Size),
            [Drawing.Imaging.ImageLockMode]::ReadOnly, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
        try {
            for ($y = 0; $y -lt $Size; $y++) {
                $address = [IntPtr]::Add($pixels.Scan0, ($Size - 1 - $y) * $pixels.Stride)
                [Runtime.InteropServices.Marshal]::Copy($address, $row, 0, $pixelBytes)
                $writer.Write($row)
                for ($x = 0; $x -lt $Size; $x++) {
                    if ($row[$x * 4 + 3] -ne 0) { continue }
                    $offset = $y * $maskStride + ($x -shr 3)
                    $mask[$offset] = [byte]($mask[$offset] -bor (0x80 -shr ($x -band 7)))
                }
            }
        } finally { $bitmap.UnlockBits($pixels) }
        $writer.Write($mask)
        return ,($stream.ToArray())
    } finally {
        foreach ($item in @($canvas, $night, $mint, $salt, $gold, $bitmap, $writer, $stream)) {
            if ($item) { $item.Dispose() }
        }
    }
}

$frames = foreach ($size in 16, 32, 64, 256) {
    [pscustomobject]@{ Size = $size; Data = New-IconFrame $size }
}
$file = [IO.File]::Open($Path, [IO.FileMode]::Create, [IO.FileAccess]::Write)
$icon = [IO.BinaryWriter]::new($file)
try {
    $icon.Write([uint16]0)
    $icon.Write([uint16]1)
    $icon.Write([uint16]$frames.Count)
    $offset = 6 + 16 * $frames.Count
    foreach ($frame in $frames) {
        $dimension = [byte]($frame.Size -band 255)
        $icon.Write($dimension)
        $icon.Write($dimension)
        $icon.Write([byte]0)
        $icon.Write([byte]0)
        $icon.Write([uint16]1)
        $icon.Write([uint16]32)
        $icon.Write([uint32]$frame.Data.Length)
        $icon.Write([uint32]$offset)
        $offset += $frame.Data.Length
    }
    foreach ($frame in $frames) { $icon.Write([byte[]]$frame.Data) }
} finally {
    $icon.Dispose()
    $file.Dispose()
}
