param(
    [Parameter(Mandatory=$true)][string]$OutDir
)

# Windows' own ClearType rendering of the same strings/size, so the app's
# JUCE text can be compared pixel-for-pixel against stock Windows.
Add-Type -AssemblyName System.Drawing

New-Item -ItemType Directory -Force $OutDir | Out-Null

$texts = @("清晰度", "环绕声", "动态增强", "低音增强", "Clarity", "Ambience", "Surround Sound", "62 Hz", "16.00 kHz")
$font = New-Object System.Drawing.Font("Microsoft YaHei", (12 * 0.75), [System.Drawing.FontStyle]::Regular, [System.Drawing.GraphicsUnit]::Point)

$w = 600
$h = 40 + $texts.Count * 30
$bmp = New-Object System.Drawing.Bitmap $w, $h
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.Clear([System.Drawing.Color]::FromArgb(224, 224, 224))
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::ClearTypeGridFit
$g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
$brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(17, 17, 17))
$y = 12
foreach ($t in $texts) {
    $g.DrawString($t, $font, $brush, 14, $y)
    $y += 30
}
$g.Dispose()
$bmp.Save((Join-Path $OutDir "native-12-regular.png"), [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
$font.Dispose()
Write-Host "wrote native-12-regular.png"
