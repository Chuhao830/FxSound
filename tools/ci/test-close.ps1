param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][string]$OutDir,
    [string]$Tag = "plain",
    [switch]$WithSettings
)

Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public class FxClose {
    public delegate bool EnumProc(IntPtr hWnd, IntPtr lParam);
    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lParam);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
    [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr hWnd, uint cmd);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint flags, uint dx, uint dy, uint data, UIntPtr extra);
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }

    public static List<IntPtr> VisibleTopLevel(uint pid) {
        var list = new List<IntPtr>();
        EnumWindows(delegate(IntPtr h, IntPtr l) {
            uint p; GetWindowThreadProcessId(h, out p);
            if (p == pid && IsWindowVisible(h) && GetWindow(h, 4) == IntPtr.Zero) list.Add(h);
            return true;
        }, IntPtr.Zero);
        return list;
    }
}
"@

[FxClose]::SetProcessDPIAware() | Out-Null
New-Item -ItemType Directory -Force $OutDir | Out-Null
$log = Join-Path $OutDir ("close-behavior-" + $Tag + ".txt")

function Write-Log($text) {
    Write-Host $text
    Add-Content -Path $log -Value $text
}

Set-Content -Path $log -Value ("=== close behavior test: " + $Tag + " ===")

$env:FXSOUND_UI_PREVIEW = "1"
$env:FXSOUND_UI_PREVIEW_CORNER = "rounded"
$env:FXSOUND_UI_PREVIEW_THEME = "light"
$env:FXSOUND_UI_PREVIEW_LANG = "zh-CN"
if ($WithSettings) { $env:FXSOUND_UI_PREVIEW_SETTINGS = "1" } else { $env:FXSOUND_UI_PREVIEW_SETTINGS = "0" }

$proc = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path -Parent $Exe) -PassThru
Start-Sleep -Seconds 12
$proc.Refresh()
Write-Log ("step1 running=" + (-not $proc.HasExited) + " pid=" + $proc.Id)

if ($proc.HasExited) { Write-Log "app exited before close test"; exit 1 }

$windows = [FxClose]::VisibleTopLevel([uint32]$proc.Id)
Write-Log ("visible windows before close: " + $windows.Count)

$target = [IntPtr]::Zero
$best = 0
foreach ($h in $windows) {
    $r = New-Object FxClose+RECT
    if ([FxClose]::GetWindowRect($h, [ref]$r)) {
        $area = ($r.Right - $r.Left) * ($r.Bottom - $r.Top)
        if ($area -gt $best) { $best = $area; $target = $h; $rect = $r }
    }
}
if ($target -eq [IntPtr]::Zero) { Write-Log "no window found"; exit 1 }
Write-Log ("main window rect: " + $rect.Left + "," + $rect.Top + " " + ($rect.Right - $rect.Left) + "x" + ($rect.Bottom - $rect.Top))

[FxClose]::SetForegroundWindow($target) | Out-Null
Start-Sleep -Milliseconds 500

# click the close (X) button in the title bar, top right corner of the window
$x = $rect.Right - 26
$y = $rect.Top + 26
Write-Log ("clicking X at " + $x + "," + $y)
[FxClose]::SetCursorPos($x, $y) | Out-Null
Start-Sleep -Milliseconds 200
[FxClose]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
Start-Sleep -Milliseconds 80
[FxClose]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)

Start-Sleep -Seconds 6
$proc.Refresh()
Write-Log ("step2 after close: running=" + (-not $proc.HasExited))
if (-not $proc.HasExited) {
    $after = [FxClose]::VisibleTopLevel([uint32]$proc.Id)
    Write-Log ("visible windows after close: " + $after.Count)
}

Write-Log ("other FxSound processes: " + ((Get-Process -Name FxSound -ErrorAction SilentlyContinue | Measure-Object).Count))

$bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
$bitmap = New-Object System.Drawing.Bitmap $bounds.Width, $bounds.Height
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$graphics.CopyFromScreen($bounds.Left, $bounds.Top, 0, 0, $bitmap.Size)
$bitmap.Save((Join-Path $OutDir ("after-close-screen-" + $Tag + ".png")), [System.Drawing.Imaging.ImageFormat]::Png)
$graphics.Dispose()
$bitmap.Dispose()

# Settings and logs live beside the exe (portable behaviour).
$appDir = Join-Path (Split-Path -Parent $Exe) "Data"
if (Test-Path $appDir) {
    Get-ChildItem $appDir | ForEach-Object { Write-Log ("appdata: " + $_.Name + " " + $_.Length) }
    Get-ChildItem $appDir -Filter *.log -ErrorAction SilentlyContinue | ForEach-Object {
        Write-Log ("--- " + $_.Name + " ---")
        Get-Content $_.FullName -Tail 40 | ForEach-Object { Write-Log $_ }
    }
}

if (-not $proc.HasExited) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue }
Get-Process -Name FxSound -ErrorAction SilentlyContinue | Stop-Process -Force -ErrorAction SilentlyContinue
