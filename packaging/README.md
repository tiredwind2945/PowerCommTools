# 打包目录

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
