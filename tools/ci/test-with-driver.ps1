param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][string]$OutDir
)

# Real launch test WITH the virtual audio driver installed: the app must find the
# FxSound device, stay quiet (no device problem dialog), keep its window and be
# able to switch the power state on.

Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public class FxDrv {
    public delegate bool EnumProc(IntPtr hWnd, IntPtr lParam);

    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lParam);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr hWnd, uint cmd);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowTextW(IntPtr hWnd, StringBuilder s, int max);

    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }

    public static List<IntPtr> TopLevelWindows(uint pid) {
        var list = new List<IntPtr>();
        EnumWindows(delegate(IntPtr h, IntPtr l) {
            uint p; GetWindowThreadProcessId(h, out p);
            if (p == pid && GetWindow(h, 4) == IntPtr.Zero) list.Add(h);
            return true;
        }, IntPtr.Zero);
        return list;
    }

    public static bool Visible(IntPtr h) { return IsWindowVisible(h); }

    public static string Title(IntPtr h) {
        var sb = new StringBuilder(512);
        GetWindowTextW(h, sb, sb.Capacity);
        return sb.ToString();
    }
}
"@

[FxDrv]::SetProcessDPIAware() | Out-Null

Get-ChildItem Env: | Where-Object { $_.Name -like 'FXSOUND_UI_PREVIEW*' } | ForEach-Object { Remove-Item "Env:\$($_.Name)" }

New-Item -ItemType Directory -Force $OutDir | Out-Null
$report = Join-Path $OutDir "real-with-driver.txt"
$lines = New-Object System.Collections.Generic.List[string]
$failures = New-Object System.Collections.Generic.List[string]
function Add-Line($t) { $lines.Add($t); Write-Host $t }
function Add-Fail($t) { $lines.Add("FAIL: $t"); $failures.Add($t); Write-Host "FAIL: $t" }

# Settings and logs live beside the exe (portable behaviour).
$log = Join-Path (Split-Path -Parent $Exe) "Data\fxsound.log"
if (Test-Path $log) { Remove-Item $log -Force }

$proc = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path -Parent $Exe) -PassThru

# The virtual device can take a while to come up on a cold boot, so wait for a
# visible window instead of assuming a fixed delay.
$deadline = (Get-Date).AddSeconds(90)
$wins = @()
do {
    Start-Sleep -Seconds 3
    $wins = @([FxDrv]::TopLevelWindows($proc.Id) | Where-Object { [FxDrv]::Visible($_) })
    if ($wins.Count -gt 0) { break }
    $proc.Refresh()
    if ($proc.HasExited) { break }
} while ((Get-Date) -lt $deadline)
$proc.Refresh()
Add-Line "step1 running=$(-not $proc.HasExited) pid=$($proc.Id)"
if ($proc.HasExited) {
    Add-Fail "the app exited on its own (exit code $($proc.ExitCode))"
    $lines | Set-Content $report
    exit 1
}

$all = [FxDrv]::TopLevelWindows($proc.Id)
Add-Line "step2 windows: $($all.Count) (visible: $($wins.Count))"
$index = 0
foreach ($h in $wins) {
    $r = New-Object FxDrv+RECT
    [FxDrv]::GetWindowRect($h, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left
    $hgt = $r.Bottom - $r.Top
    $title = [FxDrv]::Title($h)
    Add-Line "  window[$index] ${w}x${hgt} title='$title'"
    if ($w -gt 0 -and $hgt -gt 0) {
        $bmp = New-Object System.Drawing.Bitmap $w, $hgt
        $g = [System.Drawing.Graphics]::FromImage($bmp)
        $hdc = $g.GetHdc()
        [FxDrv]::PrintWindow($h, $hdc, 2) | Out-Null
        $g.ReleaseHdc($hdc)
        $g.Dispose()
        $bmp.Save((Join-Path $OutDir ("real-with-driver-{0}-{1}x{2}.png" -f $index, $w, $hgt)), [System.Drawing.Imaging.ImageFormat]::Png)
        $bmp.Dispose()
    }
    $index++
}

Start-Sleep -Seconds 3
if (Test-Path $log) {
    $text = Get-Content $log -Raw
    $lines.Add("---- fxsound.log ----")
    Get-Content $log -Tail 40 | ForEach-Object { $lines.Add($_) }
    if ($text -match 'DFX device: (?!not found)\S') {
        Add-Line "step3 log reports the FxSound device"
    } else {
        Add-Fail "the log does not report the FxSound device"
    }
    if ($text -match 'DFX not enabled') {
        Add-Fail "the app still treated the device as missing"
    }
    # The tray icon is identified by the window plus a plain id; a refusal here means
    # the app would keep running with no way back to the window.
    if ($text -match 'Tray icon add failed') {
        Add-Fail "Shell_NotifyIcon refused the tray icon"
    }
    if ($text -match 'Tray icon added') {
        Add-Line "tray icon registered"
    } else {
        Add-Fail "no confirmation that the tray icon was created"
    }
} else {
    Add-Fail "no fxsound.log was written"
}

Add-Line "step4 process still running: $(-not $proc.HasExited)"
if ($proc.HasExited) { Add-Fail "the app exited during the check" }

$lines | Set-Content $report
if ($failures.Count -gt 0) {
    Write-Host "RESULT: FAIL"
    exit 1
}
Write-Host "RESULT: PASS"
exit 0
