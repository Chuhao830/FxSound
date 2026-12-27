@echo off
chcp 936 >nul 2>&1
setlocal EnableExtensions
cd /d "%~dp0"

set "SELF=%~f0"
set "ROOT=%~dp0"
set "INF=%ROOT%Driver\fxvad.inf"
set "HWID=Root\FXVAD"
set "TOOL=%ROOT%DriverInstall.exe"

fltmc >nul 2>&1
if errorlevel 1 (
    echo 需要管理员权限，正在弹出授权窗口，请点“是”...
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath $env:SELF -Verb RunAs"
    if errorlevel 1 (
        echo.
        echo 授权没有成功。请右键这个文件，选择“以管理员身份运行”。
        pause
    )
    exit /b
)

if /i "%~1"=="install"   goto do_install
if /i "%~1"=="uninstall" goto do_uninstall
if /i "%~1"=="status"    goto do_status

:menu
echo ==================================================
echo            FxSound 便携版 驱动管理
echo ==================================================
echo.
echo    1   安装驱动并启动 FxSound（全新系统选这项）
echo    2   卸载驱动
echo    3   查看驱动状态
echo    4   退出
echo.
set "PICK="
set /p "PICK=请输入 1 2 3 4 后回车： "
if "%PICK%"=="4" exit /b 0
if "%PICK%"=="3" goto do_status
if "%PICK%"=="2" goto do_uninstall
if "%PICK%"=="1" goto do_install
echo 输入无效，请重新运行。
pause
exit /b 1

:do_install
echo.
echo [检查] 驱动文件...
if not exist "%INF%" (
    echo 找不到 %INF%
    echo 请确认本文件与 Driver 文件夹在同一个目录里。
    pause
    exit /b 1
)
if not exist "%TOOL%" (
    echo 找不到 %TOOL%
    echo 请确认本文件与 DriverInstall.exe 在同一个目录里。
    pause
    exit /b 1
)
echo [1/3] 安装驱动包...
pnputil /add-driver "%INF%" /install
echo [2/3] 创建设备节点...
"%TOOL%" install "%INF%" "%HWID%"
echo [3/3] 启动 FxSound...
start "" "%ROOT%FxSound.exe"
echo.
"%TOOL%" status "%HWID%"
echo.
echo 完成。如果 FxSound 里还是没有声音，请重启一次电脑再试。
pause
exit /b 0

:do_uninstall
echo.
echo [1/4] 退出 FxSound...
taskkill /f /im FxSound.exe >nul 2>&1
echo [2/4] 移除设备...
if exist "%TOOL%" "%TOOL%" remove "%HWID%"
echo [3/4] 删除驱动包...
if exist "%TOOL%" "%TOOL%" removedriver fxvad.inf
echo [4/4] 清理开机启动项...
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v FxSound /f >nul 2>&1
echo.
echo 卸载完成。驱动包可能要在重启后彻底消失。
pause
exit /b 0

:do_status
echo.
if exist "%TOOL%" (
    "%TOOL%" status "%HWID%"
) else (
    echo 找不到 DriverInstall.exe
)
pnputil /enum-drivers > "%TEMP%\fxsound-drv.txt" 2>nul
powershell -NoProfile -Command "$t = Get-Content -Raw '%TEMP%\fxsound-drv.txt'; if ($t -match 'fxvad') { '驱动包：已存在' } else { '驱动包：未安装' }"
echo.
pause
exit /b 0
