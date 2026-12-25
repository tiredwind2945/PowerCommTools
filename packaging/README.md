# 打包目录

- `install/bin/package104windows.bat` 和 `install/bin/package61850windows.bat`：双击后自动配置、构建和安装
  Windows Release，分别在 `install/bin` 生成对应的 `<App>_<version>_standalone.exe`，
  打包结束后窗口自动关闭。需要 CMake、Visual Studio 2022 C++ 工具、
  Qt 6.10 和 7-Zip，以及同级 PowerCommFramework 源码或已安装的框架组件。
  输出为包含运行时依赖的自解压程序，启动时解压到临时目录。
- `package_windows.ps1`：消费 `install/windows-msvc-release`，用 Qt 6
  `windeployqt` 收集 QML 和运行库，并在 `dist/` 生成 ZIP。
- `package_standalone_windows.ps1`：消费同一 Release 安装树，按 `-App` 选择
  `PowerCommTools`、`PowerComm104`、`PowerComm61850`、`PowerCommModbus` 或 `PowerComm103`（默认完整工具集）。
  独立协议包只收集对应程序所需的运行库；工具集打包另外保留已构建的工作台子程序及 LibreDWG。
  `install/bin/packagewindows.bat` 使用 `-RequireCompleteSuite` 自动构建完整工具集，必须包含
  主程序、六个子程序及 DWG 解码器，并将单文件 EXE 输出到 `install/bin`。
  日常入口默认使用 `mx5`，正式发包可双击 `install/bin/packagewindowsrelease.bat` 使用 `mx9`；
  两个入口共用构建、依赖收集和归档校验流程，且写入同名 EXE。
  可传 `-CompareCompression` 输出体积清单并对比两个压缩档位，不替换正式 EXE；
  命令和报告字段见 [构建指引](../docs/build.md)。
  脚本输出
  `dist/<App>_<version>_standalone.exe` 单文件自解压启动程序。脚本优先使用仓库内
  `packaging/tools/7zSD.sfx`，其余环境可通过 `-SfxModule <path>` 显式指定；
  SFX 模块的来源、版本与许可证见 [tools/README.md](tools/README.md)。
- `package_linux.sh`：消费已安装的套件或独立程序，生成 Linux 目录包或压缩包。
  `appimage_linux.sh` 可将目录包转换为 AppImage；套件 AppImage 包含工作台子程序。
- `packagerunlinux.sh` 从安装树生成 Linux 自解压程序。GitLab CI 只生成
  `PowerCommTools_<版本>.run`，要求工作台、六个子程序及 LibreDWG 转换器全部就绪。
  流水线将整包上传到 Nextcloud 的“测试工具”根目录。本地仍可单独打包 104、61850、Modbus 或 103。

103 需构建并安装 `PowerComm103`；CMake 开关为 `POWERCOMMTOOLS_BUILD_IEC103_APP`。
未安装 103 的套件仍可生成目录包、压缩包或 AppImage，工作台不会提供可启动的 103 工具。

打包脚本不应把 `.build/` 当作稳定输入。先执行安装，再从 `install/` 组装发布包。
