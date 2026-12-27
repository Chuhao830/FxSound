@echo off
setlocal EnableExtensions
cd /d "%~dp0"

rem 本脚本完全独立：不需要便携包里的任何文件，也不需要官方安装包。
rem 只用 Windows 自带命令（pnputil / powershell / reg / sc / taskkill）。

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
echo 会处理：虚拟声卡设备、驱动包、驱动服务、官方程序目录、
echo 开机启动项、开始菜单和桌面快捷方式、公共数据目录。
echo 配置文件 %%APPDATA%%\FxSound 会先备份到桌面，再删除。
echo.
echo 注意：如果控制面板里还能看到 FxSound，建议先在那里卸载，
echo 再跑这个脚本清残留。
echo.
set "OK="
set /p "OK=确认清理请输入 Y 后按回车（其他键退出）： "
if /i not "%OK%"=="Y" exit /b 0

set "TMPD=%TEMP%\fxsound-clean"
if not exist "%TMPD%" mkdir "%TMPD%" >nul 2>&1

echo.
echo [1/8] 结束正在运行的 FxSound 进程...
taskkill /f /im FxSound.exe >nul 2>&1
taskkill /f /im updater.exe >nul 2>&1
taskkill /f /im fxdiag.exe >nul 2>&1
taskkill /f /im fxmcp.exe >nul 2>&1

echo [2/8] 删除驱动包（会连带卸掉使用它的设备）...
set "PASS=1"
:delpkg
pnputil /enum-drivers > "%TMPD%\drv.txt" 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -Command "$t = Get-Content -Raw '%TMPD%\drv.txt'; [regex]::Matches($t, 'Published Name:\s*(\S+)[\s\S]{0,600}?Original Name:\s*(?:fxvad|dfx)[^\s]*\.inf') | ForEach-Object { $_.Groups[1].Value }" > "%TMPD%\oem.txt" 2>nul
set "FOUND="
for /f "usebackq delims=" %%i in ("%TMPD%\oem.txt") do (
    set "FOUND=1"
    echo     删除驱动包 %%i（第 %PASS% 轮）
    pnputil /delete-driver "%%i" /uninstall >> "%TMPD%\del.log" 2>&1
)
if defined FOUND (
    if "%PASS%"=="1" (
        set "PASS=2"
        goto delpkg
    )
)

echo [3/8] 清理遗留的虚拟声卡设备...
powershell -NoProfile -ExecutionPolicy Bypass -Command "Get-PnpDevice -Class MEDIA -ErrorAction SilentlyContinue | Where-Object { $_.FriendlyName -match 'FxSound' -or $_.InstanceId -match 'FXVAD' } | ForEach-Object { $_.InstanceId }" > "%TMPD%\dev.txt" 2>nul
for /f "usebackq delims=" %%i in ("%TMPD%\dev.txt") do (
    echo     移除设备 %%i
    pnputil /remove-device "%%i" >> "%TMPD%\del.log" 2>&1
)

echo [4/8] 停止并删除驱动服务...
sc stop FXVAD >nul 2>&1
sc delete FXVAD >nul 2>&1

echo [5/8] 备份并删除配置文件...
if exist "%APPDATA%\FxSound" (
    if not exist "%USERPROFILE%\Desktop\FxSound-配置备份" mkdir "%USERPROFILE%\Desktop\FxSound-配置备份" >nul 2>&1
    xcopy "%APPDATA%\FxSound" "%USERPROFILE%\Desktop\FxSound-配置备份\" /e /i /y >nul 2>&1
    echo     已备份到桌面 FxSound-配置备份
    rd /s /q "%APPDATA%\FxSound" >nul 2>&1
)

echo [6/8] 删除程序目录和公共数据...
rd /s /q "%ProgramFiles%\FxSound" >nul 2>&1
rd /s /q "%ProgramFiles(x86)%\FxSound" >nul 2>&1
rd /s /q "%ProgramData%\FxSound" >nul 2>&1

echo [7/8] 清理注册表...
reg delete "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v FxSound /f >nul 2>&1
reg delete "HKLM\SOFTWARE\FxSound" /f >nul 2>&1
reg delete "HKLM\SOFTWARE\WOW6432Node\FxSound" /f >nul 2>&1
reg delete "HKCU\Software\FxSound" /f >nul 2>&1

echo [8/8] 清理快捷方式...
del /f /q "%ProgramData%\Microsoft\Windows\Start Menu\Programs\FxSound*.lnk" >nul 2>&1
del /f /q "%USERPROFILE%\Desktop\FxSound*.lnk" >nul 2>&1
del /f /q "%PUBLIC%\Desktop\FxSound*.lnk" >nul 2>&1

echo.
echo ---- 清理结果 ----
pnputil /enum-drivers > "%TMPD%\drv2.txt" 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -Command "$t = Get-Content -Raw '%TMPD%\drv2.txt'; $m = [regex]::Matches($t, 'Original Name:\s*(?:fxvad|dfx)[^\s]*\.inf'); $p = (Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager' -Name PendingFileRenameOperations -ErrorAction SilentlyContinue).PendingFileRenameOperations -join ' '; if ($m.Count -eq 0) { '驱动包：已清除' } elseif ($p -match 'fxvad') { '驱动包：已标记删除，重启后彻底移除' } else { '驱动包：仍有残留，请再跑一次本脚本' }; if ($p -match 'fxvad') { '重启提示：请重启一次电脑，让驱动包彻底删除' }"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$d = Get-PnpDevice -Class MEDIA -ErrorAction SilentlyContinue | Where-Object { $_.FriendlyName -match 'FxSound' }; if ($d) { '虚拟声卡设备：仍存在 - ' + ($d.FriendlyName -join ', ') } else { '虚拟声卡设备：已清除' }; if (Test-Path 'C:\Program Files\FxSound') { '程序目录：仍存在' } else { '程序目录：已清除' }; if (Test-Path \"$env:APPDATA\FxSound\") { '配置目录：仍存在' } else { '配置目录：已清除' }"
echo ---- 删除过程日志 ----
if exist "%TMPD%\del.log" type "%TMPD%\del.log"
echo.
rd /s /q "%TMPD%" >nul 2>&1
echo 清理完成。
echo 如果上面提示“已标记删除，重启后彻底移除”，请先重启一次电脑，
echo 再运行便携包里的 驱动安装卸载.bat。
echo.
pause
exit /b 0
