param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][string]$OutDir,
    [string]$Tag = "real"
)

# Real (non-preview) launch test: no FxSound driver on the runner, so this exercises exactly
# the path a user hits when the virtual device is missing - the app must open, keep running
# after the message is dismissed, and keep its tray icon.

Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public class FxReal {
    public delegate bool EnumProc(IntPtr hWnd, IntPtr lParam);

    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lParam);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr hWnd, uint cmd);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hWnd, uint msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr hWnd, StringBuilder s, int max);
    [DllImport("user32.dll")] public static extern IntPtr GetClassLongPtr(IntPtr hWnd, int index);
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, System.IntPtr e);

    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }

    public static List<IntPtr> TopLevelWindows(uint pid) {
        var list = new List<IntPtr>();
        EnumWindows(delegate(IntPtr h, IntPtr l) {
            uint p; GetWindowThreadProcessId(h, out p);
            if (p == pid && GetWindow(h, 4) == IntPtr.Zero && IsWindowVisible(h)) list.Add(h);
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

[FxReal]::SetProcessDPIAware() | Out-Null

# Make sure no preview mode is inherited from the agent environment.
Remove-Item Env:\FXSOUND_UI_PREVIEW -ErrorAction SilentlyContinue
Remove-Item Env:\FXSOUND_UI_PREVIEW_SETTINGS -ErrorAction SilentlyContinue
Remove-Item Env:\FXSOUND_UI_PREVIEW_CORNER -ErrorAction SilentlyContinue
Remove-Item Env:\FXSOUND_UI_PREVIEW_THEME -ErrorAction SilentlyContinue
Remove-Item Env:\FXSOUND_UI_PREVIEW_LANG -ErrorAction SilentlyContinue
Remove-Item Env:\FXSOUND_UI_PREVIEW_PANE -ErrorAction SilentlyContinue
Remove-Item Env:\FXSOUND_UI_PREVIEW_PRESETS -ErrorAction SilentlyContinue
Remove-Item Env:\FXSOUND_UI_PREVIEW_DUMP_PRESETS -ErrorAction SilentlyContinue

New-Item -ItemType Directory -Force $OutDir | Out-Null
$report = Join-Path $OutDir "real-launch-$Tag.txt"
$lines = New-Object System.Collections.Generic.List[string]
function Add-Line($t) { $lines.Add($t); Write-Host $t }

$proc = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path -Parent $Exe) -PassThru
Start-Sleep -Seconds 15

$proc.Refresh()
Add-Line "step1 running=$(-not $proc.HasExited) pid=$($proc.Id)"
if ($proc.HasExited) {
    Add-Line "FAIL: the app exited on its own (exit code $($proc.ExitCode))"
    $lines | Set-Content $report
    throw "FxSound exited before showing any window"
}

function Save-Windows($stage) {
    $wins = [FxReal]::TopLevelWindows([uint32]$proc.Id)
    Add-Line "$stage visible windows: $($wins.Count)"
    $i = 0
    foreach ($hwnd in $wins) {
        $rect = New-Object FxReal+RECT
        if (-not [FxReal]::GetWindowRect($hwnd, [ref]$rect)) { continue }
        $w = $rect.Right - $rect.Left
        $h = $rect.Bottom - $rect.Top
        Add-Line ("  window {0}: {1}x{2} at {3},{4}" -f $i, $w, $h, $rect.Left, $rect.Top)
        if ($w -lt 200 -or $h -lt 100) { $i++; continue }

        [FxReal]::SetForegroundWindow($hwnd) | Out-Null
        Start-Sleep -Milliseconds 500

        $bitmap = New-Object System.Drawing.Bitmap $w, $h
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        $hdc = $graphics.GetHdc()
        [FxReal]::PrintWindow($hwnd, $hdc, 2) | Out-Null
        $graphics.ReleaseHdc($hdc)
        $graphics.Dispose()
        $file = Join-Path $OutDir ("real-{0}-{1}-{2}x{3}.png" -f $Tag, $stage, $w, $h)
        $bitmap.Save($file, [System.Drawing.Imaging.ImageFormat]::Png)
        $bitmap.Dispose()
        Add-Line "  saved $file"
        $i++
    }
    return $wins
}

$wins = Save-Windows "before"

# Dismiss whatever message the missing driver produced, the way a user would.
$dialog = $null
foreach ($hwnd in $wins) {
    $rect = New-Object FxReal+RECT
    [FxReal]::GetWindowRect($hwnd, [ref]$rect) | Out-Null
    $w = $rect.Right - $rect.Left
    if ($w -gt 200 -and $w -lt 900) { $dialog = $hwnd; break }
}

if ($dialog -ne $null) {
    # Click the message window's close button the way a user would: its title bar X sits a
    # little inside the top-right corner.
    $r = New-Object FxReal+RECT
    [FxReal]::GetWindowRect($dialog, [ref]$r) | Out-Null
    $x = $r.Right - 32
    $y = $r.Top + 32
    Add-Line "dismissing message window by clicking X at $x,$y"
    [FxReal]::SetForegroundWindow($dialog) | Out-Null
    Start-Sleep -Milliseconds 400
    [System.Windows.Forms.Cursor]::Position = New-Object System.Drawing.Point($x, $y)
    Start-Sleep -Milliseconds 200
    Add-Type -MemberDefinition '[DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, uint d, System.IntPtr e);' -Name Mouse -Namespace Win32 -PassThru | Out-Null
    [Win32.Mouse]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
    Start-Sleep -Milliseconds 60
    [Win32.Mouse]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
    Start-Sleep -Seconds 3
}
else {
    Add-Line "no message window found"
}

$proc.Refresh()
Add-Line "step2 after dismiss running=$(-not $proc.HasExited)"
if ($proc.HasExited) {
    Add-Line "FAIL: the app quit when the message was dismissed"
    $lines | Set-Content $report
    throw "FxSound quit after the device message was dismissed"
}

Start-Sleep -Seconds 3
$wins2 = Save-Windows "after"

$main = $wins2 | Where-Object {
    $r = New-Object FxReal+RECT
    [FxReal]::GetWindowRect($_, [ref]$r) | Out-Null
    ($r.Right - $r.Left) -gt 900
}

if ($main.Count -eq 0) {
    Add-Line "FAIL: main window is not visible after dismissing the message"
    $lines | Set-Content $report
    throw "main window missing after dismiss"
}

# Settings and logs live beside the exe (portable behaviour).
$appdata = Join-Path (Split-Path -Parent $Exe) "Data"
if (Test-Path (Join-Path $appdata "fxsound.log")) {
    Add-Line "--- fxsound.log (tail) ---"
    Get-Content (Join-Path $appdata "fxsound.log") -Tail 40 | ForEach-Object { Add-Line $_ }
}
if (Test-Path (Join-Path $appdata "fxsound.dmp")) {
    Add-Line "NOTE: fxsound.dmp exists (the app crashed at some point)"
}
else {
    Add-Line "no crash dump"
}

# The tray icon must really be created: hiding the window without it would leave the
# app running with no visible way back.
$log_file = Join-Path $appdata "fxsound.log"
if (Test-Path $log_file) {
    $log_text = Get-Content $log_file -Raw
    if ($log_text -match 'Tray icon add failed') {
        Add-Line "FAIL: Shell_NotifyIcon refused the tray icon"
        $lines | Set-Content $report
        throw "the tray icon could not be created"
    }
    if ($log_text -match 'Tray icon added') {
        Add-Line "tray icon registered"
    }
    else {
        Add-Line "FAIL: no confirmation that the tray icon was created"
        $lines | Set-Content $report
        throw "the tray icon was never created"
    }
}

# Now do what the user did: click the main window's close button while the app is in this
# degraded (no device) state, and check that it only hides to the tray.
if ($main.Count -gt 0) {
    $mh = $main[0]
    $mr = New-Object FxReal+RECT
    [FxReal]::GetWindowRect($mh, [ref]$mr) | Out-Null
    [FxReal]::SetForegroundWindow($mh) | Out-Null
    Start-Sleep -Milliseconds 500
    $x = $mr.Right - 26
    $y = $mr.Top + 26
    Add-Line "clicking main window X at $x,$y"
    [FxReal]::SetCursorPos($x, $y) | Out-Null
    Start-Sleep -Milliseconds 200
    [FxReal]::mouse_event(0x0002, 0, 0, 0, [IntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [FxReal]::mouse_event(0x0004, 0, 0, 0, [IntPtr]::Zero)
    Start-Sleep -Seconds 6

    $proc.Refresh()
    Add-Line "step3 after X: running=$(-not $proc.HasExited)"
    if ($proc.HasExited) {
        Add-Line "FAIL: the app quit when the window was closed in the no-device state"
        $lines | Set-Content $report
        throw "app quit on close in the no-device state"
    }

    $wins3 = Save-Windows "closed"
    $vis = 0
    foreach ($h in $wins3) {
        $r = New-Object FxReal+RECT
        [FxReal]::GetWindowRect($h, [ref]$r) | Out-Null
        if (($r.Right - $r.Left) -gt 900) { $vis++ }
    }
    Add-Line "main windows still visible after X: $vis"
    if ($vis -ne 0) {
        Add-Line "FAIL: the main window is still on screen after X"
        $lines | Set-Content $report
        throw "window not hidden after X"
    }
    Add-Line "PASS: window hidden, process and tray icon kept"
}

$lines | Set-Content $report

Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 2
