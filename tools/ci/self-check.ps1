param(
    [Parameter(Mandatory=$true)][string]$Exe,
    [Parameter(Mandatory=$true)][string]$OutDir
)

# Runtime self-check on a real Windows machine (the CI runner):
#   1. a clean first launch must come up with the factory look (light + square corners)
#      and must write its settings / log beside the exe;
#   2. settings written by hand must be honoured on the next launch (dark + rounded);
#   3. the log must be free of errors, and the bundled preset files must be intact.

Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;

public class FxCheck {
    public delegate bool EnumProc(IntPtr hWnd, IntPtr lParam);

    [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc cb, IntPtr lParam);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
    [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
    [DllImport("user32.dll")] public static extern IntPtr GetWindow(IntPtr hWnd, uint cmd);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();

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
}
"@

[FxCheck]::SetProcessDPIAware() | Out-Null

foreach ($v in @('FXSOUND_UI_PREVIEW','FXSOUND_UI_PREVIEW_SETTINGS','FXSOUND_UI_PREVIEW_CORNER',
                 'FXSOUND_UI_PREVIEW_THEME','FXSOUND_UI_PREVIEW_LANG','FXSOUND_UI_PREVIEW_PANE',
                 'FXSOUND_UI_PREVIEW_PRESETS','FXSOUND_UI_PREVIEW_DUMP_PRESETS',
                 'FXSOUND_UI_PREVIEW_POWER','FXSOUND_UI_PREVIEW_VIEW')) {
    Remove-Item "Env:\$v" -ErrorAction SilentlyContinue
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
$report = Join-Path $OutDir "self-check.txt"
$lines = New-Object System.Collections.Generic.List[string]
$failures = 0
function Add-Line($t) { $lines.Add($t); Write-Host $t }
function Check($cond, $ok_text, $bad_text) {
    if ($cond) { Add-Line "PASS: $ok_text" }
    else { Add-Line "FAIL: $bad_text"; $script:failures++ }
}

$exe_dir = Split-Path -Parent $Exe
$data_dir = Join-Path $exe_dir "Data"
$settings = Join-Path $data_dir "FxSound.settings"
$log_file = Join-Path $data_dir "fxsound.log"

#--------------------------------------------------------------- launch helper
function Start-App {
    $p = Start-Process -FilePath $Exe -WorkingDirectory $exe_dir -PassThru
    Start-Sleep -Seconds 14
    $p.Refresh()
    return $p
}

function Get-MainWindow($proc) {
    foreach ($h in [FxCheck]::TopLevelWindows([uint32]$proc.Id)) {
        $r = New-Object FxCheck+RECT
        [FxCheck]::GetWindowRect($h, [ref]$r) | Out-Null
        if (($r.Right - $r.Left) -gt 900 -and ($r.Bottom - $r.Top) -gt 400) { return $h }
    }
    return $null
}

function Save-Shot($hwnd, $name) {
    $r = New-Object FxCheck+RECT
    [FxCheck]::GetWindowRect($hwnd, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left
    $h = $r.Bottom - $r.Top
    [FxCheck]::SetForegroundWindow($hwnd) | Out-Null
    Start-Sleep -Milliseconds 700
    $bmp = New-Object System.Drawing.Bitmap $w, $h
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $hdc = $g.GetHdc()
    [FxCheck]::PrintWindow($hwnd, $hdc, 2) | Out-Null
    $g.ReleaseHdc($hdc)
    $g.Dispose()
    $file = Join-Path $OutDir $name
    $bmp.Save($file, [System.Drawing.Imaging.ImageFormat]::Png)
    return $bmp
}

function Mean-Luma($bmp) {
    $sum = 0.0; $count = 0
    for ($y = 0; $y -lt $bmp.Height; $y += 7) {
        for ($x = 0; $x -lt $bmp.Width; $x += 7) {
            $c = $bmp.GetPixel($x, $y)
            $sum += 0.299 * $c.R + 0.587 * $c.G + 0.114 * $c.B
            $count++
        }
    }
    if ($count -eq 0) { return 0 }
    return [math]::Round($sum / $count, 1)
}

#--------------------------------------------------------------- 1. clean first launch
if (Test-Path $data_dir) { Remove-Item -Recurse -Force $data_dir }
Add-Line "=== launch 1: no Data folder, factory defaults expected ==="

$proc = Start-App
Check (-not $proc.HasExited) "app stays up on a clean first launch" "app exited on a clean first launch"
if ($proc.HasExited) { $lines | Set-Content $report; exit 1 }

$win = Get-MainWindow $proc
Check ($null -ne $win) "main window is visible" "main window missing"
if ($null -eq $win) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue; $lines | Set-Content $report; exit 1 }

$bmp = Save-Shot $win "self-check-default.png"
$luma = Mean-Luma $bmp
Add-Line "  default window mean luma = $luma (light theme is well above 150, dark below 80)"
Check ($luma -gt 120) "default theme is the light one" "default theme did not come up light (luma $luma)"
$corner = $bmp.GetPixel(3, 3)
Add-Line ("  default top-left pixel = ({0},{1},{2})" -f $corner.R, $corner.G, $corner.B)
$bmp.Dispose()

# JUCE only flushes a properties file once a value has actually changed, so a brand new
# install may legitimately have no file yet - record which of the two happened.
Add-Line ("  settings file present after first launch: " + (Test-Path $settings))
Check (Test-Path $log_file) "log written to Data\fxsound.log" "no log beside the exe"
if (Test-Path $settings) {
    Add-Line "--- FxSound.settings ---"
    Get-Content $settings | ForEach-Object { Add-Line "  $_" }
    # The file is a JUCE properties XML; untouched keys simply stay absent and the
    # code falls back to its own defaults, so "absent or 1" both mean light.
    $text = Get-Content $settings -Raw
    Check (($text -notmatch 'name="theme_mode"') -or ($text -match 'name="theme_mode"\s+val="1"')) "theme_mode defaults to light" "theme_mode is not light by default"
    Check (($text -notmatch 'name="corner_style"') -or ($text -match 'name="corner_style"\s+val="0"')) "corner_style defaults to square" "corner_style is not square by default"
}

Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 3

#--------------------------------------------------------------- 2. settings round trip
Add-Line "=== launch 2: dark theme + rounded corners written by hand ==="
New-Item -ItemType Directory -Force $data_dir | Out-Null
$text = '<?xml version="1.0" encoding="UTF-8"?>' + "`r`n<PROPERTIES>`r`n</PROPERTIES>`r`n"
if (Test-Path $settings) { $text = Get-Content $settings -Raw }
$text = $text -replace '<VALUE name="theme_mode"[^/]*/>', ''
$text = $text -replace '<VALUE name="corner_style"[^/]*/>', ''
$extra = '<VALUE name="theme_mode" val="0"/><VALUE name="corner_style" val="1"/>'
if ($text -match '</PROPERTIES>') { $text = $text -replace '</PROPERTIES>', ($extra + '</PROPERTIES>') }
else { $text = '<?xml version="1.0" encoding="UTF-8"?>' + "`r`n<PROPERTIES>" + $extra + '</PROPERTIES>' + "`r`n" }
Set-Content -Path $settings -Value $text -NoNewline
Add-Line "  settings prepared: theme_mode val=0, corner_style val=1"
Add-Line ("  file now reads: " + ((Get-Content $settings -Raw) -replace "`r`n", ' '))

$proc = Start-App
Check (-not $proc.HasExited) "app stays up with hand written settings" "app exited with hand written settings"
$win2 = $null
if (-not $proc.HasExited) { $win2 = Get-MainWindow $proc }
Check ($null -ne $win2) "main window is visible on the second launch" "main window missing on the second launch"

if ($null -ne $win2) {
    $bmp2 = Save-Shot $win2 "self-check-dark-rounded.png"
    $luma2 = Mean-Luma $bmp2
    Add-Line "  dark window mean luma = $luma2"
    Check ($luma2 -lt 90) "dark theme from the settings file is applied" "dark theme from the settings file was ignored (luma $luma2)"
    $c2 = $bmp2.GetPixel(2, 2)
    Add-Line ("  dark top-left pixel = ({0},{1},{2})" -f $c2.R, $c2.G, $c2.B)
    $bmp2.Dispose()
}

Add-Line "=== settings must survive a relaunch that changed nothing ==="
if (Test-Path $settings) {
    $text = Get-Content $settings -Raw
    Add-Line ("  theme_mode kept at 0: " + ($text -match 'name="theme_mode"\s+val="0"'))
    Add-Line ("  corner_style kept at 1: " + ($text -match 'name="corner_style"\s+val="1"'))
    Check (($text -match 'name="theme_mode"\s+val="0"') -and ($text -match 'name="corner_style"\s+val="1"')) "the app does not drop the saved theme / corner style" "the saved theme / corner style was lost"
}

Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 3

#--------------------------------------------------------------- 3. log + bundled files
Add-Line "=== log and bundled files ==="
if (Test-Path $log_file) {
    $log = Get-Content $log_file -Raw
    Add-Line "--- fxsound.log (tail) ---"
    Get-Content $log_file -Tail 60 | ForEach-Object { Add-Line "  $_" }
    $bad = ($log -split "`n") | Where-Object { $_ -match 'ERROR|Exception|failed|crash|assert' }
    Check ($bad.Count -eq 0) "log has no error lines" ("log has $($bad.Count) error lines: " + (($bad | Select-Object -First 5) -join ' | '))
}
Check (-not (Test-Path (Join-Path $data_dir "fxsound.dmp"))) "no crash dump was produced" "a crash dump exists"

$preset_dir = Join-Path $exe_dir "Factsoft"
$fac = @()
if (Test-Path $preset_dir) { $fac = Get-ChildItem $preset_dir -Filter *.fac }
Check ($fac.Count -eq 24) "24 preset files are present" "expected 24 preset files, found $($fac.Count)"

$bad_preset = 0
foreach ($f in $fac) {
    $l = Get-Content $f.FullName -TotalCount 3
    if ($l.Count -lt 3 -or $l[0] -notmatch 'CLASS1' -or $l[1] -notmatch '9: Version' -or [string]::IsNullOrWhiteSpace($l[2])) {
        Add-Line "  bad preset header: $($f.Name)"
        $bad_preset++
    }
}
Check ($bad_preset -eq 0) "every preset keeps its CLASS1 / version / name header" "$bad_preset preset files have a broken header"

$ascii_named = @($fac | Where-Object { $_.BaseName -match '[A-Za-z]' })
Check ($ascii_named.Count -eq 24) "all preset file names carry the English half of the bilingual name" "some preset file names lost the English half"

Add-Line "=== summary ==="
Add-Line "failures: $failures"
$lines | Set-Content $report
Write-Host "report written to $report"
if ($failures -gt 0) { throw "$failures self-check assertions failed" }
