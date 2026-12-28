param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][string]$OutDir,
    [Parameter(Mandatory=$true)][string]$Prefix,
    [string]$Corner = "square",
    [string]$Theme = "dark",
    [string]$Lang = "",
    [string]$Pane = "",
    [switch]$Settings,
    [switch]$Presets,
    [switch]$Hover,
    [switch]$PowerOn,
    [switch]$Lite,
    [switch]$Gpu
)

Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public class FxWin {
    public delegate bool EnumProc(IntPtr hWnd, IntPtr lParam);

    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lParam);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr hWnd, uint cmd);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr hWnd, StringBuilder s, int max);
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);

    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }

    public static List<IntPtr> TopLevelWindows(uint pid) {
        var list = new List<IntPtr>();
        EnumWindows(delegate(IntPtr h, IntPtr l) {
            uint p; GetWindowThreadProcessId(h, out p);
            if (p == pid && GetWindow(h, 4 /*GW_OWNER*/) == IntPtr.Zero && IsWindowVisible(h)) list.Add(h);
            return true;
        }, IntPtr.Zero);
        return list;
    }

    public static string Title(IntPtr h) {
        var sb = new StringBuilder(512);
        GetWindowTextW(h, sb, sb.Capacity);
        return sb.ToString();
    }
}
"@

[FxWin]::SetProcessDPIAware() | Out-Null

$env:FXSOUND_UI_PREVIEW = "1"
$env:FXSOUND_UI_PREVIEW_CORNER = $Corner
$env:FXSOUND_UI_PREVIEW_THEME = $Theme
$env:FXSOUND_UI_PREVIEW_LANG = $Lang
$env:FXSOUND_UI_PREVIEW_PANE = $Pane
if ($PowerOn) { $env:FXSOUND_UI_PREVIEW_POWER = "1" } else { $env:FXSOUND_UI_PREVIEW_POWER = "0" }
if ($Lite) { $env:FXSOUND_UI_PREVIEW_VIEW = "lite" } else { $env:FXSOUND_UI_PREVIEW_VIEW = "" }
if ($Gpu) { $env:FXSOUND_UI_PREVIEW_GPU = "1" } else { $env:FXSOUND_UI_PREVIEW_GPU = "0" }
if ($Settings) { $env:FXSOUND_UI_PREVIEW_SETTINGS = "1" } else { $env:FXSOUND_UI_PREVIEW_SETTINGS = "0" }
if ($Presets) {
    $env:FXSOUND_UI_PREVIEW_PRESETS = "1"
    New-Item -ItemType Directory -Force $OutDir | Out-Null
    $env:FXSOUND_UI_PREVIEW_DUMP_PRESETS = Join-Path $OutDir "preset-names.txt"
} else {
    $env:FXSOUND_UI_PREVIEW_PRESETS = "0"
    $env:FXSOUND_UI_PREVIEW_DUMP_PRESETS = ""
}

New-Item -ItemType Directory -Force $OutDir | Out-Null

$proc = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path -Parent $Exe) -PassThru
Start-Sleep -Seconds 12

$proc.Refresh()
if ($proc.HasExited) { throw "FxSound exited before the UI could be captured (exit code $($proc.ExitCode))" }

$windows = [FxWin]::TopLevelWindows([uint32]$proc.Id)
Write-Host "top level windows: $($windows.Count)"

$index = 0
foreach ($hwnd in $windows) {
    $rect = New-Object FxWin+RECT
    if (-not [FxWin]::GetWindowRect($hwnd, [ref]$rect)) { continue }
    $w = $rect.Right - $rect.Left
    $h = $rect.Bottom - $rect.Top
    if ($w -lt 50 -or $h -lt 50) { continue }

    [FxWin]::SetForegroundWindow($hwnd) | Out-Null
    Start-Sleep -Milliseconds 600

    $bitmap = New-Object System.Drawing.Bitmap $w, $h
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $hdc = $graphics.GetHdc()
    $ok = [FxWin]::PrintWindow($hwnd, $hdc, 2)
    $graphics.ReleaseHdc($hdc)
    $graphics.Dispose()

    $title = [FxWin]::Title($hwnd) -replace '[^A-Za-z0-9]+', '_'
    $file = Join-Path $OutDir ("{0}-{1}-{2}x{3}-{4}.png" -f $Prefix, $index, $w, $h, $title)
    $bitmap.Save($file, [System.Drawing.Imaging.ImageFormat]::Png)
    $bitmap.Dispose()
    Write-Host "saved $file (PrintWindow=$ok)"
    $index++

    if ($Hover) {
        # Hover states: park the real cursor on the power button and on the close
        # button so JUCE repaints its over state, then capture again.
        $rightEdge = [int]$rect.Right
        $topEdge = [int]$rect.Top
        $hoverY = $topEdge + 33
        $powerX = $rightEdge - 132
        $closeX = $rightEdge - 30

        foreach ($name in @('power', 'close')) {
            if ($name -eq 'power') { $cursorX = $powerX } else { $cursorX = $closeX }

            [FxWin]::SetCursorPos($cursorX, $hoverY) | Out-Null
            Start-Sleep -Milliseconds 800

            $hoverBitmap = New-Object System.Drawing.Bitmap $w, $h
            $hoverGraphics = [System.Drawing.Graphics]::FromImage($hoverBitmap)
            $hoverHdc = $hoverGraphics.GetHdc()
            [FxWin]::PrintWindow($hwnd, $hoverHdc, 2) | Out-Null
            $hoverGraphics.ReleaseHdc($hoverHdc)
            $hoverGraphics.Dispose()

            $hoverFile = Join-Path $OutDir ("{0}-{1}-hover-{2}-{3}x{4}.png" -f $Prefix, $index, $name, $w, $h)
            $hoverBitmap.Save($hoverFile, [System.Drawing.Imaging.ImageFormat]::Png)
            $hoverBitmap.Dispose()
            Write-Host "saved hover state $hoverFile"
        }

        [FxWin]::SetCursorPos(0, 0) | Out-Null
    }
}

Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 3
