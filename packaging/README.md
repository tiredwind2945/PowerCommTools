# 打包目录

- `package_windows.ps1`：消费 `install/windows-msvc-release`，用 Qt 6
  `windeployqt` 收集 QML 和运行库，并在 `dist/` 生成 ZIP。
- `package_linux.sh`：Linux 发布入口；目前只校验安装树。目标发行版和
  AppImage/目录包方案确定后再加入部署逻辑。

打包脚本不应把 `.build/` 当作稳定输入。先执行安装，再从 `install/` 组装发布包。
