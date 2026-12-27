@echo off
setlocal EnableExtensions
cd /d "%~dp0"

set "TOOL=%~dp0DriverInstall.exe"

rem 需要管理员权限
fltmc >nul 2>&1
if errorlevel 1 (
    echo 正在请求管理员权限，请在弹窗里点“是”...
    powershell -NoProfile -ExecutionPolicy Bypass -Command "Start-Process -FilePath '%~f0' -ArgumentList '%*' -Verb RunAs"
    exit /b 0
)

echo ==================================================
echo          清理官方 FxSound 残留
echo ==================================================
echo.
echo 会处理：官方程序目录、虚拟声卡设备、驱动包、驱动服务、
echo 开机启动项、开始菜单和桌面快捷方式、公共数据目录。
echo 配置文件 %%APPDATA%%\FxSound 会先备份到桌面，再删除。
echo.
set "OK="
set /p "OK=确认清理请输入 Y 后按回车（其他键退出）： "
if /i not "%OK%"=="Y" exit /b 0

echo.
echo [1/7] 结束正在运行的 FxSound 进程...
taskkill /f /im FxSound.exe >nul 2>&1
taskkill /f /im updater.exe >nul 2>&1
taskkill /f /im fxdiag.exe >nul 2>&1

echo [2/7] 移除虚拟声卡设备...
if exist "%TOOL%" (
    "%TOOL%" removeall
) else (
    echo    没找到 DriverInstall.exe，跳过设备移除
)

echo [3/7] 删除驱动包...
if exist "%TOOL%" "%TOOL%" removedriver fxvad.inf

echo [4/7] 停止并删除驱动服务...
sc stop FXVAD >nul 2>&1
sc delete FXVAD >nul 2>&1

echo [5/7] 备份并删除配置文件...
if exist "%APPDATA%\FxSound" (
    if not exist "%USERPROFILE%\Desktop\FxSound-配置备份" mkdir "%USERPROFILE%\Desktop\FxSound-配置备份" >nul 2>&1
    xcopy "%APPDATA%\FxSound" "%USERPROFILE%\Desktop\FxSound-配置备份\" /e /i /y >nul 2>&1
    rd /s /q "%APPDATA%\FxSound" >nul 2>&1
)

echo [6/7] 删除程序目录和公共数据...
rd /s /q "%ProgramFiles%\FxSound" >nul 2>&1
rd /s /q "%ProgramFiles(x86)%\FxSound" >nul 2>&1
rd /s /q "%ProgramData%\FxSound" >nul 2>&1

echo [7/7] 清理注册表和快捷方式...
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v FxSound /f >nul 2>&1
reg delete "HKLM\SOFTWARE\FxSound" /f >nul 2>&1
reg delete "HKLM\SOFTWARE\WOW6432Node\FxSound" /f >nul 2>&1
reg delete "HKCU\Software\FxSound" /f >nul 2>&1
del /f /q "%ProgramData%\Microsoft\Windows\Start Menu\Programs\FxSound*.lnk" >nul 2>&1
del /f /q "%USERPROFILE%\Desktop\FxSound*.lnk" >nul 2>&1
del /f /q "%PUBLIC%\Desktop\FxSound*.lnk" >nul 2>&1

echo.
echo 清理完成。现在可以运行 驱动安装卸载.bat 选 1。
echo 配置备份在桌面 FxSound-配置备份 文件夹。
echo.
pause
exit /b 0
