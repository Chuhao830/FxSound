FxSound 便携版（直角界面）使用说明
=================================================

一、全新系统第一次使用（只需做一次）
  1. 把整个 Sound 文件夹放到你想放的位置，例如 D:\Sound
  2. 双击「FxSound-驱动安装与卸载.bat」
  3. 在弹出的用户账户控制窗口里点「是」
  4. 选 1（安装驱动并启动 FxSound）
  装完后 FxSound 会自动启动，界面上的电源按钮可以点亮，预设可以正常选择。

  为什么需要这一步：FxSound 处理声音靠的是一块虚拟声卡驱动
  （FxSound Audio Enhancer）。这个驱动是系统级组件，必须管理员授权写进系统，
  任何便携程序都无法绕过。本脚本只装驱动，不安装官方 FxSound 程序、
  不建桌面快捷方式、不改开机项。

二、日常使用
  - 直接双击 FxSound.exe
  - 升级：只把新的 FxSound.exe 覆盖进来，驱动不需要重装
  - 开机自动启动：设置 → 常规 → 勾选「随 Windows 启动」

三、界面
  - 默认直角风格；设置 → 常规 → 「直角风格界面」取消勾选即可回到官方原版圆角
  - 预设名称已按官方 .fac 文件名清单翻译成中文

四、卸载
  双击「FxSound-驱动安装与卸载.bat」，选 2（卸载驱动）。
  配置文件在 %APPDATA%\FxSound，需要彻底清理时手动删除该文件夹。

五、包内文件
  FxSound.exe                     主程序（便携，免安装）
  Driver\fxvad.inf / fxvad.sys    FxSound 官方虚拟声卡驱动（微软 WHQL 签名）
  Driver\fxvadNTAMD64.cat         驱动签名目录
  DriverInstall.exe               创建设备节点的小工具（等价于 devcon install）
  Factsoft\                       12 个官方预设 .fac
  Fonts\                          界面字体
  FxSound-驱动安装与卸载.bat       驱动安装 / 卸载

  驱动版本 14.1.0.0（2021-03-17），来自官方安装包 fxsound_setup.exe。
