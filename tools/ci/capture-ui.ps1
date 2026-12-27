param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][string]$OutFile,
    [string]$Corner = "square",
    [switch]$Settings
)

Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System;
using System.Runtime.InteropServices;
public class FxWin32 {
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
"@

[FxWin32]::SetProcessDPIAware() | Out-Null

$env:FXSOUND_UI_PREVIEW = "1"
$env:FXSOUND_UI_PREVIEW_CORNER = $Corner
if ($Settings) { $env:FXSOUND_UI_PREVIEW_SETTINGS = "1" } else { $env:FXSOUND_UI_PREVIEW_SETTINGS = "0" }

$proc = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path -Parent $Exe) -PassThru
Start-Sleep -Seconds 10

$proc.Refresh()
if ($proc.HasExited) { throw "FxSound exited before the UI could be captured (exit code $($proc.ExitCode))" }
if ($proc.MainWindowHandle -ne [IntPtr]::Zero) { [FxWin32]::SetForegroundWindow($proc.MainWindowHandle) | Out-Null }
Start-Sleep -Seconds 2

$bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
$bitmap = New-Object System.Drawing.Bitmap $bounds.Width, $bounds.Height
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$graphics.CopyFromScreen($bounds.Left, $bounds.Top, 0, 0, $bitmap.Size)
$bitmap.Save($OutFile, [System.Drawing.Imaging.ImageFormat]::Png)
$graphics.Dispose()
$bitmap.Dispose()

Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
Write-Host "saved $OutFile"
