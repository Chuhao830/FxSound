@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "ROOT=%~dp0"
set "INF=%ROOT%Driver\fxvad.inf"
set "HWID=Root\FXVAD"
set "TOOL=%ROOT%DriverInstall.exe"

rem 驱动是系统级组件，必须用管理员身份运行
fltmc >nul 2>&1
if errorlevel 1 (
    echo 正在请求管理员权限，请在弹窗里点“是”...
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -ArgumentList '%*' -Verb RunAs"
    exit /b 0
)

if /i "%~1"=="install"   goto do_install
if /i "%~1"=="uninstall" goto do_uninstall
if /i "%~1"=="status"    goto do_status

:menu
cls
echo ==================================================
echo             FxSound 便携版 驱动管理
echo ==================================================
echo.
echo    1   安装驱动并启动 FxSound（全新系统选这项）
echo    2   卸载驱动
echo    3   查看驱动状态
echo    4   退出
echo.
set "CHOICE="
set /p "CHOICE=请输入 1 2 3 4 后按回车： "
if "%CHOICE%"=="1" goto do_install
if "%CHOICE%"=="2" goto do_uninstall
if "%CHOICE%"=="3" goto do_status
if "%CHOICE%"=="4" exit /b 0
goto menu

:do_install
echo.
echo [1/3] 正在把虚拟声卡驱动注册到系统驱动库...
pnputil /add-driver "%INF%" /install
echo.
echo [2/3] 正在创建 FxSound 音频设备...
"%TOOL%" install "%INF%" "%HWID%"
if errorlevel 1 goto install_failed
echo.
echo [3/3] 正在启动 FxSound...
start "" "%ROOT%FxSound.exe"
echo.
echo 完成。以后直接双击 FxSound.exe 就能用。
echo 升级只替换新的 FxSound.exe，驱动不用重装。
echo 想让软件开机自动启动：设置 - 常规 - 勾选“随 Windows 启动”。
echo.
pause
exit /b 0

:install_failed
echo.
echo 驱动安装失败。请确认：
echo    1. 当前是 64 位 Windows 10 / 11
echo    2. 已在用户账户控制弹窗里点了“是”
echo    3. 没有安全软件拦截驱动安装
echo.
pause
exit /b 1

:do_uninstall
echo.
echo [1/4] 正在关闭 FxSound...
taskkill /f /im FxSound.exe >nul 2>&1
echo [2/4] 正在移除音频设备...
"%TOOL%" remove "%HWID%"
echo [3/4] 正在删除驱动包...
"%TOOL%" removedriver fxvad.inf
echo [4/4] 正在清除开机启动项...
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v FxSound /f >nul 2>&1
echo.
echo 卸载完成。配置文件还在 %%APPDATA%%\FxSound，需要彻底清理可手动删除该文件夹。
echo.
pause
exit /b 0

:do_status
echo.
"%TOOL%" status "%HWID%"
if errorlevel 1 (
    echo 当前系统里没有 FxSound 音频设备，请先选 1 安装驱动。
) else (
    echo 驱动正常，FxSound 可以正常处理声音。
)
echo.
pause
exit /b 0
