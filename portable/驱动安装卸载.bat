@echo off
chcp 936 >nul 2>&1
setlocal EnableExtensions
cd /d "%~dp0"

set "SELF=%~f0"
set "ROOT=%~dp0"
set "INF=%ROOT%Driver\fxvad.inf"
set "HWID=Root\FXVAD"
set "TOOL=%ROOT%DriverInstall.exe"

rem 已经提权过就不再提权，避免反复弹窗
if defined FXCLEV goto after_elevate

rem 用账户完整性级别判断是否管理员（fltmc 在部分系统上服务未启动会一直失败，不能用它判断）
set "ADMIN="
whoami /groups 2>nul | findstr /c:"S-1-16-12288" >nul 2>&1 && set "ADMIN=1"
if defined ADMIN goto after_elevate
goto elevate

:elevate
echo 需要管理员权限，正在弹出授权窗口，请点“是”...
set "FXCLEV=1"
powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath $env:SELF -Verb RunAs"
if errorlevel 1 (
    echo.
    echo 授权没有成功。请右键这个文件，选“以管理员身份运行”。
    pause
)
exit /b

:after_elevate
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
if "%PICK%"=="1" goto do_install
if "%PICK%"=="2" goto do_uninstall
if "%PICK%"=="3" goto do_status
if "%PICK%"=="4" exit /b 0
echo 输入无效。
pause
exit /b 1

:do_install
echo.
if not exist "%INF%" (
    echo [错误] 找不到 %INF%
    echo 请确认本文件和 Driver 文件夹在同一个目录。
    goto done
)
if not exist "%TOOL%" (
    echo [错误] 找不到 %TOOL%
    echo 请确认本文件和 DriverInstall.exe 在同一个目录。
    goto done
)
echo [1/3] 安装驱动包...
pnputil /add-driver "%INF%" /install
echo.
echo [2/3] 创建设备节点...
"%TOOL%" install "%INF%" "%HWID%"
echo.
echo [3/3] 以普通权限启动 FxSound...
if exist "%ROOT%FxSound.exe" (
    explorer.exe "%ROOT%FxSound.exe"
    echo 已发起启动。窗口没出现的话，请双击本目录里的 FxSound.exe 再试，
    echo 并运行同目录的 诊断信息.bat，把生成的 诊断日志.txt 发给我。
) else (
    echo [错误] 找不到 FxSound.exe
)
echo.
"%TOOL%" status "%HWID%"
goto done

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
echo 卸载完成。驱动包可能要重启后才彻底消失。
goto done

:do_status
echo.
if exist "%TOOL%" (
    "%TOOL%" status "%HWID%"
) else (
    echo [错误] 找不到 DriverInstall.exe
)
pnputil /enum-drivers > "%TEMP%\fxsound-drv.txt" 2>nul
powershell -NoProfile -Command "$t = Get-Content -Raw '%TEMP%\fxsound-drv.txt'; if ($t -match 'fxvad') { '驱动包：已安装' } else { '驱动包：未安装' }"
goto done

:done
echo.
echo ==================================================
if not defined FX_NOPAUSE echo 按任意键关闭这个窗口。
echo ==================================================
if not defined FX_NOPAUSE pause >nul
exit /b 0
