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
  独立协议包只收集对应程序所需的运行库；默认工具集另外包含五个工作台子程序及 LibreDWG。
  脚本输出
  `dist/<App>_<version>_standalone.exe` 单文件自解压启动程序。脚本优先使用仓库内
  `packaging/tools/7zSD.sfx`，其余环境可通过 `-SfxModule <path>` 显式指定；
  SFX 模块的来源、版本与许可证见 [tools/README.md](tools/README.md)。
- `package_linux.sh`：消费已安装的套件或独立程序，生成 Linux 目录包或压缩包。
  `appimage_linux.sh` 可将目录包转换为 AppImage；套件 AppImage 包含五个子程序。
- `packagerunlinux.sh`：从安装树生成独立的 104、61850 或 Modbus 自解压程序。
  GitLab 为三者生成作业产物；自动上传只覆盖 104 和 61850。

打包脚本不应把 `.build/` 当作稳定输入。先执行安装，再从 `install/` 组装发布包。
