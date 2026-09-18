# 打包目录

- `package_windows.ps1`：消费 `install/windows-msvc-release`，用 Qt 6
  `windeployqt` 为四个入口（`PowerCommTools`、`PowerComm104`、`PowerComm61850`、
  `PowerCommModbus`）收集 Qt 运行库、插件和 QML 模块，并在 `dist/` 生成 ZIP。
- `package_linux.sh`：Linux 发布入口；目前只校验安装树。目标发行版和
  AppImage/目录包方案确定后再加入部署逻辑。
- `windowsimage/`：`qt6-win11` Runner 使用的 Windows 构建镜像定义
  （`Dockerfile`）与构建脚本（`buildimage_windows.ps1`），生成
  `local/qt-builder:6.10.2-cpp17-win11`。只能在支持 Windows 容器的 Windows 主机上构建。

打包脚本不应把 `.build/` 当作稳定输入。先执行安装，再从 `install/` 组装发布包。
