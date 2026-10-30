# 打包目录

- `install/bin/package104windows.bat` 和 `install/bin/package61850windows.bat`：双击后自动配置、构建和安装
  Windows Release，分别在 `install/bin` 生成对应的 `<App>_<version>_standalone.exe`，
  打包结束后窗口自动关闭。需要 CMake、Visual Studio 2022 C++ 工具、
  Qt 6.10 和 7-Zip，以及同级 PowerCommFramework 源码或已安装的框架组件。
  输出为包含运行时依赖的自解压程序，启动时解压到临时目录。
- `package_windows.ps1`：消费 `install/windows-msvc-release`，用 Qt 6
  `windeployqt` 收集 QML 和运行库，并在 `dist/` 生成 ZIP。
- `package_standalone_windows.ps1`：消费同一 Release 安装树，按 `-App` 选择
  `PowerCommTools`、`PowerComm104`、`PowerComm61850` 或 `PowerCommModbus`（默认完整工具集），
  只收集该程序所需的 Qt/QML、插件、传递 DLL 和 VC 运行库，输出
  `dist/<App>_<version>_standalone.exe` 单文件自解压启动程序。脚本优先使用仓库内
  `packaging/tools/7zSD.sfx`，其余环境可通过 `-SfxModule <path>` 显式指定；
  SFX 模块的来源、版本与许可证见 [tools/README.md](tools/README.md)。
- `package_linux.sh`：Linux 发布入口；目前只校验安装树。目标发行版和
  AppImage/目录包方案确定后再加入部署逻辑。

打包脚本不应把 `.build/` 当作稳定输入。先执行安装，再从 `install/` 组装发布包。
