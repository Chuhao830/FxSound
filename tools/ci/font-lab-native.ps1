param(
    [Parameter(Mandatory=$true)][string]$OutDir
)

# Draws the same strings Windows itself would draw with ClearType, so the app's
# JUCE (grey anti-aliased) text can be judged against a real native reference.
Add-Type -AssemblyName System.Drawing

New-Item -ItemType Directory -Force $OutDir | Out-Null

function New-RefBitmap([string]$family, [float]$px, [bool]$bold, [string]$file) {
    $texts = @("清晰度", "环绕声", "动态增强", "低音增强", "Clarity", "Ambience", "Surround Sound", "62 Hz", "16.00 kHz")
    $style = if ($bold) { [System.Drawing.FontStyle]::Bold } else { [System.Drawing.FontStyle]::Regular }
    # 1 pt = 4/3 px at 96 dpi
    $font = New-Object System.Drawing.Font($family, ($px * 0.75), $style, [System.Drawing.GraphicsUnit]::Point)

    $w = 760
    $h = 40 + $texts.Count * 30
    $bmp = New-Object System.Drawing.Bitmap $w, $h
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.Clear([System.Drawing.Color]::FromArgb(224, 224, 224))
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::ClearTypeGridFit
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::None
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(17, 17, 17))
    $y = 12
    foreach ($t in $texts) {
        $g.DrawString($t, $font, $brush, 14, $y)
        $y += 30
    }
    $g.Dispose()
    $bmp.Save((Join-Path $OutDir $file), [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    $font.Dispose()
}

New-RefBitmap "Microsoft YaHei" 12 $false "native-12-regular.png"
New-RefBitmap "Microsoft YaHei" 12 $true  "native-12-bold.png"
New-RefBitmap "Microsoft YaHei" 14 $false "native-14-regular.png"
New-RefBitmap "Microsoft YaHei" 16 $true  "native-16-bold.png"

Get-ChildItem $OutDir -Filter "native-*.png" | Format-Table Name, Length