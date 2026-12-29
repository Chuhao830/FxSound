param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][string]$OutDir,
    [string]$Prefix = "presets-open-zh"
)

# Opens the preset dropdown and captures the list, so the localized preset names can be
# checked on the runner instead of on the user's machine.

Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public class FxPop {
    public delegate bool EnumProc(IntPtr hWnd, IntPtr lParam);

    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lParam);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr hWnd, uint cmd);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, System.IntPtr e);
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);

    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }

    public static List<IntPtr> Windows(uint pid) {
        var list = new List<IntPtr>();
        EnumWindows(delegate(IntPtr h, IntPtr l) {
            uint p; GetWindowThreadProcessId(h, out p);
            if (p == pid && IsWindowVisible(h)) list.Add(h);
            return true;
        }, IntPtr.Zero);
        return list;
    }

    public static void Click(int x, int y) {
        SetCursorPos(x, y);
        System.Threading.Thread.Sleep(150);
        mouse_event(0x0002, 0, 0, 0, IntPtr.Zero);
        System.Threading.Thread.Sleep(60);
        mouse_event(0x0004, 0, 0, 0, IntPtr.Zero);
    }
}
"@

[FxPop]::SetProcessDPIAware() | Out-Null

$env:FXSOUND_UI_PREVIEW = "1"
$env:FXSOUND_UI_PREVIEW_CORNER = "square"
$env:FXSOUND_UI_PREVIEW_THEME = "light"
$env:FXSOUND_UI_PREVIEW_LANG = "zh-CN"
$env:FXSOUND_UI_PREVIEW_SETTINGS = "0"
$env:FXSOUND_UI_PREVIEW_PRESETS = "1"
$env:FXSOUND_UI_PREVIEW_DUMP_PRESETS = ""
# Opens the list from inside the app; clicking on the runner is not reliable.
$env:FXSOUND_UI_PREVIEW_OPEN_PRESETS = "1"
$env:FXSOUND_UI_PREVIEW_DUMP_POPUP = Join-Path $OutDir "presets-open-zh-bounds.txt"

New-Item -ItemType Directory -Force $OutDir | Out-Null

$proc = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path -Parent $Exe) -PassThru
Start-Sleep -Seconds 12
$proc.Refresh()
if ($proc.HasExited) { throw "FxSound exited before the preset list could be captured" }

$main = $null
foreach ($h in [FxPop]::Windows([uint32]$proc.Id)) {
    $r = New-Object FxPop+RECT
    [FxPop]::GetWindowRect($h, [ref]$r) | Out-Null
    if (($r.Right - $r.Left) -gt 900 -and ($r.Bottom - $r.Top) -gt 400) { $main = $h; $mainRect = $r; break }
}
if ($main -eq $null) { throw "main window not found" }

Write-Host "main window at $($mainRect.Left),$($mainRect.Top) $($mainRect.Right - $mainRect.Left)x$($mainRect.Bottom - $mainRect.Top)"
[FxPop]::SetForegroundWindow($main) | Out-Null
Start-Sleep -Milliseconds 700

# Preset combo box sits near the top-left of the window.
$cx = $mainRect.Left + 265
$cy = $mainRect.Top + 112
Write-Host "opening the preset list at $cx,$cy"
# The list is opened by FXSOUND_UI_PREVIEW_OPEN_PRESETS inside the app: synthetic clicks
# did not reliably open it on the runner, and a second click would just close it again.
Start-Sleep -Seconds 3

$idx = 0
foreach ($h in [FxPop]::Windows([uint32]$proc.Id)) {
    if ($h -eq $main) { continue }
    $r = New-Object FxPop+RECT
    [FxPop]::GetWindowRect($h, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left
    $hh = $r.Bottom - $r.Top
    if ($w -lt 80 -or $hh -lt 80) { continue }
    Write-Host "extra window $idx at $($r.Left),$($r.Top) ${w}x${hh}"

    $bitmap = New-Object System.Drawing.Bitmap $w, $hh
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $hdc = $graphics.GetHdc()
    [FxPop]::PrintWindow($h, $hdc, 2) | Out-Null
    $graphics.ReleaseHdc($hdc)
    $graphics.Dispose()
    $bitmap.Save((Join-Path $OutDir ("{0}-print-{1}.png" -f $Prefix, $idx)), [System.Drawing.Imaging.ImageFormat]::Png)
    $bitmap.Dispose()

    # Screen copy as a fallback for windows PrintWindow cannot render.
    $screen = New-Object System.Drawing.Bitmap $w, $hh
    $g2 = [System.Drawing.Graphics]::FromImage($screen)
    $g2.CopyFromScreen($r.Left, $r.Top, 0, 0, (New-Object System.Drawing.Size($w, $hh)))
    $g2.Dispose()
    $screen.Save((Join-Path $OutDir ("{0}-screen-{1}.png" -f $Prefix, $idx)), [System.Drawing.Imaging.ImageFormat]::Png)
    $screen.Dispose()
    $idx++
}

Write-Host "extra windows captured: $idx"

# Screen copy of the window area, so the open list is visible even when the popup is
# not enumerable as a separate window on this runner.
$w2 = 620
$h2 = $mainRect.Bottom - $mainRect.Top
$screen = New-Object System.Drawing.Bitmap $w2, $h2
$g3 = [System.Drawing.Graphics]::FromImage($screen)
$g3.CopyFromScreen($mainRect.Left, $mainRect.Top, 0, 0, (New-Object System.Drawing.Size($w2, $h2)))
$g3.Dispose()
$screen.Save((Join-Path $OutDir ("{0}-screen.png" -f $Prefix)), [System.Drawing.Imaging.ImageFormat]::Png)
$screen.Dispose()
Write-Host "screen copy saved"
if (Test-Path $env:FXSOUND_UI_PREVIEW_DUMP_POPUP) {
    Write-Host "--- popup bounds ---"
    Get-Content $env:FXSOUND_UI_PREVIEW_DUMP_POPUP | ForEach-Object { Write-Host $_ }
    $late = [System.IO.Path]::ChangeExtension($env:FXSOUND_UI_PREVIEW_DUMP_POPUP, ".late.txt")
    $late = [System.IO.Path]::Combine([System.IO.Path]::GetDirectoryName($env:FXSOUND_UI_PREVIEW_DUMP_POPUP), [System.IO.Path]::GetFileNameWithoutExtension($env:FXSOUND_UI_PREVIEW_DUMP_POPUP) + "-late.txt")
    if (Test-Path $late) { Write-Host "--- desktop 400ms later ---"; Get-Content $late | ForEach-Object { Write-Host $_ } }
}
Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
