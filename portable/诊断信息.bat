@echo off
chcp 936 >nul 2>&1
setlocal EnableExtensions
cd /d "%~dp0"

set "ROOT=%~dp0"
set "OUT=%~dp0诊断日志.txt"
set "SELF=%~f0"

echo 正在收集信息，请等十几秒...
echo 收集结果会写进：%OUT%

> "%OUT%" echo ==================================================
>> "%OUT%" echo FxSound 便携版 诊断日志
>> "%OUT%" echo 生成时间：%DATE% %TIME%
>> "%OUT%" echo 目录：%ROOT%
>> "%OUT%" echo ==================================================
>> "%OUT%" echo.
>> "%OUT%" echo [1] 系统信息
>> "%OUT%" ver
>> "%OUT%" echo.
>> "%OUT%" echo [2] 当前账户与权限
whoami /groups | findstr /i "Administrators S-1-16-12288 S-1-16-8192" >> "%OUT%"
>> "%OUT%" echo.
>> "%OUT%" echo [3] FxSound 驱动包
>> "%OUT%" pnputil /enum-drivers
>> "%OUT%" echo.
>> "%OUT%" echo [4] 声音类设备
>> "%OUT%" powershell -NoProfile -Command "Get-PnpDevice -Class MEDIA -ErrorAction SilentlyContinue | Select-Object FriendlyName, InstanceId, Status, Problem | Format-List"
>> "%OUT%" echo.
>> "%OUT%" echo [5] 音频端点
>> "%OUT%" powershell -NoProfile -Command "Get-PnpDevice -Class AudioEndpoint -ErrorAction SilentlyContinue | Select-Object FriendlyName, InstanceId, Status | Format-List"
>> "%OUT%" echo.
>> "%OUT%" echo [6] 驱动服务 FXVAD
>> "%OUT%" sc query FXVAD
>> "%OUT%" echo.
>> "%OUT%" echo [7] 正在运行的 FxSound 进程
>> "%OUT%" tasklist /fi "imagename eq FxSound.exe"
>> "%OUT%" echo.
>> "%OUT%" echo.
>> "%OUT%" echo [7b] 显示缩放与渲染方式
>> "%OUT%" reg query "HKCU\Control Panel\Desktop\PerMonitorSettings" 2>nul | findstr /i "DpiValue"
>> "%OUT%" powershell -NoProfile -Command "Add-Type -AssemblyName System.Windows.Forms; [System.Windows.Forms.Screen]::PrimaryScreen.Bounds | Format-List Width,Height"
>> "%OUT%" powershell -NoProfile -Command "$p = Join-Path '%~dp0Data' 'FxSound.settings'; if (Test-Path $p) { Select-String -Path $p -Pattern 'gpu_render|theme_mode|run_minimized' | ForEach-Object { $_.Line.Trim() } } else { '没有找到 FxSound.settings' }"
>> "%OUT%" echo.
>> "%OUT%" echo [8] 便携数据目录 Data（设置与日志都放在这里）
>> "%OUT%" dir /b "%~dp0Data" 2>nul
>> "%OUT%" echo.
>> "%OUT%" echo [9] 应用日志 fxsound.log（末尾 200 行）
>> "%OUT%" powershell -NoProfile -Command "$p1 = Join-Path '%~dp0Data' 'fxsound.log'; $p2 = Join-Path $env:APPDATA 'FxSound\fxsound.log'; if (Test-Path $p1) { Get-Content $p1 -Tail 200 } elseif (Test-Path $p2) { Get-Content $p2 -Tail 200 } else { '没有找到 fxsound.log' }"
>> "%OUT%" echo.
>> "%OUT%" echo [10] 最近的崩溃与错误事件
>> "%OUT%" powershell -NoProfile -Command "Get-WinEvent -LogName Application -MaxEvents 60 -ErrorAction SilentlyContinue | Where-Object { $_.LevelDisplayName -match '错误|Error' } | Select-Object -First 15 TimeCreated, ProviderName, Message | Format-List"
>> "%OUT%" echo.
>> "%OUT%" echo [11] 尝试启动 FxSound 并观察 10 秒
if /i "%~1"=="noapp" (
    >> "%OUT%" echo 已跳过自动启动（noapp）
    goto skipapp
)
taskkill /f /im FxSound.exe >nul 2>&1
if not exist "%~dp0FxSound.exe" (
    >> "%OUT%" echo 目录里没有 FxSound.exe
    goto skipapp
)
>> "%OUT%" echo 正在启动 %~dp0FxSound.exe
start "" "%~dp0FxSound.exe"
powershell -NoProfile -Command "Start-Sleep -Seconds 10"
>> "%OUT%" tasklist /fi "imagename eq FxSound.exe"
:skipapp
>> "%OUT%" echo [12] 启动后应用日志（末尾 200 行）
>> "%OUT%" powershell -NoProfile -Command "$p1 = Join-Path '%~dp0Data' 'fxsound.log'; $p2 = Join-Path $env:APPDATA 'FxSound\fxsound.log'; if (Test-Path $p1) { Get-Content $p1 -Tail 200 } elseif (Test-Path $p2) { Get-Content $p2 -Tail 200 } else { '没有找到 fxsound.log' }"

echo.
echo 收集完成，已经写入：%OUT%
echo 请把这个 诊断日志.txt 发给我。
echo.
if not defined FX_NOPAUSE echo 按任意键关闭这个窗口。
if not defined FX_NOPAUSE pause >nul
exit /b 0
