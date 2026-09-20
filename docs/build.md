# 构建说明

## Windows

本机推荐 Qt 6.10.3 + MSVC 2022 x64：

Qt 安装需要包含 LinguistTools（`lupdate` / `lrelease`），构建时将中英文翻译嵌入程序。
翻译维护及独立语言测试见 [界面语言与翻译](internationalization.md)。

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
cmake --install .build/windows-msvc-debug --config Debug
```

默认 Build Preset 会构建四个 GUI 目标：

```text
powercommtools   -> PowerCommTools.exe
powercomm104     -> PowerComm104.exe
powercomm61850   -> PowerComm61850.exe
powercommmodbus  -> PowerCommModbus.exe
```

只开发某个入口时可显式指定目标：

```powershell
cmake --build .build/windows-msvc-debug --config Debug --target powercomm104 --parallel 4
cmake --build .build/windows-msvc-debug --config Debug --target powercomm61850 --parallel 4
cmake --build .build/windows-msvc-debug --config Debug --target powercommmodbus --parallel 4
```

也可在配置时通过 `POWERCOMMTOOLS_BUILD_SUITE`、`POWERCOMMTOOLS_BUILD_IEC104_APP`、
`POWERCOMMTOOLS_BUILD_IEC61850_APP` 和 `POWERCOMMTOOLS_BUILD_MODBUS_APP` 分别关闭不需要的
可执行目标。

四个入口共享 `PowerComm.Controls`、`PowerComm.Services` 和 `PowerComm.AppSupport` QML
模块。`powercomm104`、`powercomm61850` 和 `powercommmodbus` 分别只增加 IEC104、IEC61850
和 Modbus 模块；只有 `powercommtools` 链接完整工具集的导航、网络、文件分析及全部协议页面。
因此显式构建某个独立入口不会把其他产品协议模块或完整工具集 QML 模块带入该目标。

Release 与发布：

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
cmake --install .build/windows-msvc-release --config Release
powershell -ExecutionPolicy Bypass -File packaging/package_windows.ps1
```

项目的 Build Preset 默认构建四个 GUI 程序及其必要依赖。即使配置时启用
`POWERCOMMTOOLS_BUILD_TESTS=ON`，普通的默认构建也不会自动生成测试程序；测试必须按下文
显式指定目标构建和运行。

本机 Qt 路径会自动回退到 `C:/Qt/6.10.3/msvc2022_64`。其他机器通过
`-DCMAKE_PREFIX_PATH=<Qt目录>` 或用户级 CMake preset 指定，不提交绝对路径配置。

PowerCommFramework 开发环境默认从同级 `../powercommframework` 源码树构建，
基础 preset 显式设置 `POWERCOMM_FRAMEWORK_SOURCE_DIR`。协议与数据能力位于其 `core/` 目录，
进程日志使用其 `foundation/` 目录中的 Logging 组件。其他仓库布局可通过
`-DPOWERCOMM_FRAMEWORK_SOURCE_DIR=<PowerCommFramework源码目录>` 整体覆盖，也可使用
`POWERCOMMCORE_SOURCE_DIR` 或 `POWERCOMM_FOUNDATION_SOURCE_DIR` 分别指定组件。

已有构建目录如果缓存的是迁移前 `../powercommcore` 默认路径，重新配置时会自动
切换到新 Core 目录；显式设置的其他 Core 路径保持不变。源码树不存在时，CMake 使用
`find_package(PowerCommCore)` 和 `find_package(PowerCommFoundation COMPONENTS Logging)`
消费预先安装的组件包。PowerCommTools 当前启用的 Core 组件统一使用 Qt 6，IEC61850 Server
固定使用 libiec61850 后端。

DWG 浏览使用 GNU LibreDWG `dwg2dxf`（锁定 0.13.4）。完整标签源码位于
`3rdparty/libredwg`，主工程会把 LibreDWG 裁剪为禁用写入和 JSON 的静态私有库，
只依赖构建 `dwg2dxf`，并安装到 `libexec/libredwg`。PowerCommTools 仍通过独立进程
调用它，不直接链接 LibreDWG。

`packaging/package_windows.ps1` 只消费 `cmake --install` 产生的 `dwg2dxf.exe`，不再联网
下载预编译运行时。打包时会从 vendored 源码生成对应归档放入发布包；
`-LibreDwgRuntimeDir` 仅保留为显式运行时覆盖。依赖来源、许可证和本地调整记录在
[`3rdparty/libredwg/README.md`](../3rdparty/libredwg/README.md)。

## Linux

确保 Qt 6.10+、CMake 3.22+ 和 Ninja 可用，并让 `CMAKE_PREFIX_PATH` 指向 Qt：

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
cmake --install .build/linux-debug
```

## GitLab CI 持续集成

仓库根目录的 `.gitlab-ci.yml` 定义了推送到 `main` 分支后的自动发布流程：

- `build_linux`：在带 `qt6-ubuntu22` 标签的 Runner 上执行 Release 构建，
  使用 `local/qt-builder:6.10.2-cpp17-ubuntu22.04` 构建镜像；
  先通过 `GITLAB_DEPENDENCY_USER` / `GITLAB_DEPENDENCY_PASSWORD` 克隆同级
  PowerCommFramework，再以 Ninja 生成器配置并构建，产物安装到 `install/`；
  随后用 `packaging/package_linux.sh`（`PACKAGE_NO_TARBALL=1`，不生成 tar.gz）
  收集 Qt/PowerCommCore 共享库、Qt 插件、QML 模块与 LibreDWG 运行时，再经
  `packaging/appimage_linux.sh` 生成四个自包含单文件 AppImage
  （`PowerCommTools`、`PowerComm104`、`PowerComm61850`、`PowerCommModbus`），
  作为 artifacts 保留。
- `publish_to_nextcloud`：拉取 `build_linux` 的 artifacts，将四个
  `<应用>-<版本>-x86_64.AppImage` 通过 WebDAV 上传到 `NEXTCLOUD_DAV_URL` 目录。
- `build_windows`：在带 `qt6-win11` 标签的 Windows Runner 上执行 Release 构建，
  使用 `local/qt-builder:6.10.2-cpp17-win11` 构建镜像；先克隆同级 PowerCommFramework，
  再用 `Visual Studio 17 2022` 生成器配置并构建，产物安装到 `install/`；随后用
  `packaging/package_windows.ps1` 对四个入口分别执行 `windeployqt`，收集 Qt 运行库、
  插件、QML 模块与 LibreDWG 运行时，生成 `PowerCommTools_<版本>_windows_x64.zip`，
  作为 artifacts 保留。
- `publish_to_nextcloud_windows`：拉取 `build_windows` 的 artifacts，将
  `PowerCommTools_<版本>_windows_x64.zip` 上传到与 Linux 相同的 `NEXTCLOUD_DAV_URL` 目录。

四个 AppImage 合计约 180MB，GitLab 实例的 artifacts 大小上限需不小于 512MB
（本环境已在 `gitlab.rb` 设置 `gitlab_rails['artifacts_max_size'] = 512`，并在管理设置中
将 `max_artifacts_size` 更新为 512）。

`NEXTCLOUD_PASSWORD`（上传密码）、`GITLAB_DEPENDENCY_USER` 与
`GITLAB_DEPENDENCY_PASSWORD`（框架依赖克隆凭据）由 GitLab Runner 的
`config.toml` `environment` 注入，无需在项目 Settings → CI/CD → Variables 中重复配置。
认证方式与公开的 WebDAV 地址与 pointmatchguide 保持一致。Linux（`qt6-ubuntu22`）与
Windows（`qt6-win11`）两个 Runner 都需要注入上述三个变量。

### Windows 构建镜像

`build_windows` 与 `publish_to_nextcloud_windows` 使用
`local/qt-builder:6.10.2-cpp17-win11` 容器镜像。该镜像不由本仓库流水线构建，需先在支持
Windows 容器的 Windows 主机上生成：

```powershell
powershell -ExecutionPolicy Bypass -File packaging/windowsimage/buildimage_windows.ps1
```

镜像定义位于 `packaging/windowsimage/Dockerfile`，包含 MSVC 2022 生成工具（VCTools 工作负载）、
Qt 6.10.2 `msvc2022_64`（含 QtSerialPort、QtSvg、QtQuickControls2 与 LinguistTools 的
`lupdate`/`lrelease`）、CMake、Ninja、Git 和 Python。镜像内已设置 `CMAKE_PREFIX_PATH` 并把
Qt 的 `bin` 加入 `PATH`，流水线只需通过 `image:` 引用，无需再传入 Qt 路径。Windows 容器只能在
Windows 主机上构建和运行，无法在 Linux 主机或 Linux Runner 上生成；脚本的 `-Registry` /
`-Push` 参数用于把镜像推送到部署目标，`-BaseImage` 用于更换与宿主版本匹配的基础镜像。

`build_windows` 指向 Windows Runner 的构建环境，脚本行为与 `build_linux` 对齐，区别仅在生成器
（`Visual Studio 17 2022`）、平台部署工具（`windeployqt`）和交付物格式（ZIP）。

AppImage 是 CI 的正式交付形态：单文件、内含 Qt 库/插件/QML 与 `dwg2dxf`，目标机无需安装
Qt，直接 `chmod +x` 双击或命令行执行即可；LibreDWG 因架构约定以独立进程运行，随 AppImage
内置于 `usr/libexec/libredwg`。构建镜像内置了 AppImageKit 的 `appimagetool`
（x86_64，封装的包装脚本固定 `ARCH=x86_64`）。

`packaging/package_linux.sh` 同时用于本地发布：消费 `install/` 目录中已安装的四个 Release
可执行文件，将其与通过 `ldd` 收集的 Qt/PowerCommCore 共享库、Qt 插件与 QML 模块打包为
自包含的 tar.gz，并生成带 `LD_LIBRARY_PATH` / `QT_PLUGIN_PATH` / `QML2_IMPORT_PATH` 的
启动脚本。本地验证时可显式执行：

```bash
bash packaging/package_linux.sh install/linux-release dist
```

## 输出目录

- `.build/<preset>`：编译中间文件；
- `install/<preset>`：安装后的可运行目录；
- `dist/`：部署目录和最终压缩包。

## 独立测试验证

使用 Qt 6.10 与 MSVC 2022，在独立目录中只构建指定测试及必要依赖：

```powershell
cmake -S . -B .build/architecturetestsqt610 -G "Visual Studio 17 2022" -A x64 -DPOWERCOMMTOOLS_BUILD_TESTS=ON -DCMAKE_PREFIX_PATH=<Qt6.10目录>
cmake --build .build/architecturetestsqt610 --config Debug --target scdviewercontrollertest networkdiagnostichelperstest iec104clienttest communicationlogtest applicationnavigationtest --parallel 4
ctest --test-dir .build/architecturetestsqt610 -C Debug -R "^(scdviewercontroller|networkdiagnostichelpers|iec104clientcontroller|communicationlog|applicationnavigation)$" --output-on-failure
```

应用日志接入的独立回归：

```powershell
cmake --build .build/architecturetestsqt610/tests/applicationlogging --config Debug --target applicationloggingtest --parallel 4
ctest --test-dir .build/architecturetestsqt610 -C Debug -R "^applicationlogging$" --output-on-failure --no-tests=error
```

`applicationnavigation` 验证页面装配和首页导航，不创建主窗口或启动主程序。
应用与这些测试链接同一组模块静态库；模块依赖与 QML 注册边界见架构说明。
各模块测试清单位于 `tests/<module>/CMakeLists.txt`；需要保留的视觉测试截图写入对应
测试目标的构建目录，不写入源码树或进程启动目录。

IEC104 Server 的独立回归：

```powershell
cmake --build .build/architecturetestsqt610 --config Debug --target iec104servertest iec104clienttest applicationnavigationtest --parallel 4
ctest --test-dir .build/architecturetestsqt610 -C Debug -R "^(iec104servercontroller|iec104clientcontroller|applicationnavigation)$" --output-on-failure
```

Server 测试在 `tests/iec104server` 使用独立 CMake 二进制目录，避免同一 QML URI 的
宿主覆盖彼此生成的 qmldir 资源。Core 扩展还应在 Core 独立构建中验证协议与安装消费；
不以主程序构建替代这些测试。
链路健壮性压力与长稳（1000 次重连、异常链路、高并发、内存长期运行）及消毒器可用性见
[IEC104 健壮性自动化流程](iec104robustness.md)。

## 独立共享控件测试

控件测试也由 `tests/CMakeLists.txt` 的 `controls` 子目录登记。
只验证共享 QML 控件时，可以单独配置，不依赖协议和文件解析模块：

```powershell
cmake -S tests/controls -B .build/controlsqt610 -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH=<Qt6.10目录>
cmake --build .build/controlsqt610 --config Debug --target styledcontrolstest --parallel 4
ctest --test-dir .build/controlsqt610 -C Debug -R "^styledcontrols$" --output-on-failure
```

测试覆盖输入、只读、禁用、键盘选择、滚动条拖动、菜单触发、弹窗确认/取消，
并在测试目录生成控件截图；不创建主窗口或启动主程序。
