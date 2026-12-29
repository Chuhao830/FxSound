param(
    [Parameter(Mandatory=$true)][string]$OutDir
)

# Builds one "app vs Windows ClearType" sheet per font variant so the font
# choice is made from real pixels on a real Windows runner.
Add-Type -AssemblyName System.Drawing

function Load-Bitmap([string]$path) {
    $bytes = [System.IO.File]::ReadAllBytes($path)
    $ms = New-Object System.IO.MemoryStream(,$bytes)
    return New-Object System.Drawing.Bitmap($ms)
}

function Get-InkMin([System.Drawing.Bitmap]$bmp, [int]$x, [int]$y, [int]$w, [int]$h) {
    $min = 255
    for ($j = $y; $j -lt ($y + $h); $j += 1) {
        for ($i = $x; $i -lt ($x + $w); $i += 1) {
            $c = $bmp.GetPixel($i, $j)
            $v = [int](($c.R + $c.G + $c.B) / 3)
            if ($v -lt $min) { $min = $v }
        }
    }
    return $min
}

$variants = Get-ChildItem $OutDir -Filter "v*-0-*.png" | Sort-Object Name

foreach ($file in $variants) {
    $name = $file.BaseName -replace "-0-.*$", ""
    $app = Load-Bitmap $file.FullName

    $ink = Get-InkMin $app 58 300 90 20
    Write-Host ("VARIANT {0}: ink min in label area = {1} (bg 224)" -f $name, $ink)

    $cropA = $app.Clone((New-Object System.Drawing.Rectangle 40, 288, 210, 242), $app.PixelFormat)
    $cropB = $app.Clone((New-Object System.Drawing.Rectangle 240, 462, 330, 40), $app.PixelFormat)

    $isBold = $name -match "b$"
    $size = [int]($name -replace "^v(\d+).*$", '$1')
    $nativeFile = "native-12-regular.png"
    if ($isBold -and $size -eq 12) { $nativeFile = "native-12-bold.png" }
    if (-not $isBold -and $size -eq 14) { $nativeFile = "native-14-regular.png" }
    if ($isBold -and $size -eq 16) { $nativeFile = "native-16-bold.png" }
    $native = Load-Bitmap (Join-Path $OutDir $nativeFile)

    $zoom = 3
    $pad = 16
    $w = $native.Width * $zoom + $pad * 3 + 560 * $zoom
    $h = [Math]::Max($native.Height, 300) * $zoom + 70
    $sheet = New-Object System.Drawing.Bitmap $w, $h
    $g = [System.Drawing.Graphics]::FromImage($sheet)
    $g.Clear([System.Drawing.Color]::White)
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half

    $font = New-Object System.Drawing.Font("Segoe UI", 14, [System.Drawing.FontStyle]::Bold)
    $brush = [System.Drawing.Brushes]::Black
    $g.DrawString(("APP  {0}" -f $name), $font, $brush, $pad, 8)
    $g.DrawString("WINDOWS ClearType reference", $font, $brush, ($pad * 2 + $native.Width * $zoom), 8)

    $g.DrawImage($native, (New-Object System.Drawing.Rectangle ($pad * 2 + $native.Width * $zoom), 50, ($native.Width * $zoom), ($native.Height * $zoom)))
    $g.DrawImage($cropA, (New-Object System.Drawing.Rectangle $pad, 50, ($cropA.Width * $zoom), ($cropA.Height * $zoom)))
    $g.DrawImage($cropB, (New-Object System.Drawing.Rectangle ($pad + 10), (50 + $cropA.Height * $zoom + 12), ($cropB.Width * $zoom), ($cropB.Height * $zoom)))

    $g.Dispose()
    $out = Join-Path $OutDir ("sheet-{0}.png" -f $name)
    $sheet.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
    $sheet.Dispose()
    Write-Host "wrote $out"
}

Get-ChildItem $OutDir -Filter "sheet-*.png" | Format-Table Name, Length