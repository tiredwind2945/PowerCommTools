# 构建说明

[English](build.md) · **简体中文**

## Windows

本机推荐 Qt 6.10.3 + MSVC 2022 x64：

Qt 安装需要包含 LinguistTools（`lupdate` / `lrelease`），构建时将中英文翻译嵌入程序。
翻译维护及独立语言测试见 [界面语言与翻译](internationalization.zh-CN.md)。

### 一键构建脚本

`install\bin\build.bat`（与 Linux 的 `install/bin/build.sh` 对应）自动初始化本机 Visual Studio
2022 的 MSVC x64 环境，编译和安装工作台及 104、61850、Modbus、103、文件浏览、网络诊断，
共七个 EXE，默认输出到 `install\bin`。增量构建会重新配置，使旧缓存也启用 IEC103；
同级 PowerCommFramework 需要包含 IEC103 诊断主站（`91c97ff` 或包含该提交的版本）：

```bat
install\bin\build.bat                                  :: Release，自动查找 Qt 6.10 及以上版本
install\bin\build.bat Debug                            :: 调试版
install\bin\build.bat Release clean                    :: 清理本脚本构建目录后重新编译
install\bin\build.bat -qt C:\Qt\6.10.3\msvc2022_64 -jobs 8
install\bin\build.bat -install-dir install\alternate  :: 安装到独立目录
```

双击脚本后，窗口会等待构建结束并显示完整结果，再按任意键关闭；成功与失败的输出均保存到
`.build/build-win.log`。自动化调用可设置 `POWERCOMMTOOLS_NO_PAUSE=1`，退出码仍按构建结果返回。
构建采用增量方式；源码未变化时会复用已有 EXE，文件修改时间也会保留。需要重新编译全部源码时使用 `Release clean`。

脚本使用 `.build\windows-local-<release|debug>` 作为构建目录，与 preset 的
`.build\windows-msvc-<config>` 互不影响。编译时在 MSBuild 项目和各项目的 MSVC 编译任务之间
分配并行度，`-jobs` 可调整总并行规模。安装时会把 Qt 运行库、QML 模块以及
`libexec\libredwg\dwg2dxf.exe` 一并部署到 `install`。
Windows 部署会复用未变化的运行库；如果安装日志报告文件被占用且需要更新，请先关闭正在使用该文件的程序，再重新执行脚本。
也可使用 `-install-dir <目录>` 将本次结果安装到另一套目录；该目录的 `bin` 包含新程序及其运行库，原安装目录不会被更新。

Windows 安装布局：

- 运行完整的 `build.bat` 后，`install\bin` 包含七个可执行文件、`qt.conf`、构建脚本以及 windeployqt 部署的 Qt 运行时 DLL；
- `qt.conf` 以 `Prefix = ..` 指向安装根，插件和 QML 模块分别位于 `install\plugins` 和 `install\qml`；
- Qt DLL 必须与可执行文件同目录：Windows 加载器只搜索可执行文件目录、系统目录和 `PATH`，
  `qt.conf` 不能改变 DLL 搜索路径。无需配置 `PATH` 即可双击启动。

也可以手工按预设构建：

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug
cmake --install .build/windows-msvc-debug --config Debug
```

通用 Build Preset 只显式构建工作台、104、61850、Modbus；完整套件请使用上述脚本。
工作台及六个子程序对应的编译目标：

```text
powercommtools   -> PowerCommTools.exe
powercomm104     -> PowerComm104.exe
powercomm61850   -> PowerComm61850.exe
powercommmodbus  -> PowerCommModbus.exe
powercomm103     -> PowerComm103.exe
powercommfiles   -> PowerCommFiles.exe
powercommnetwork -> PowerCommNetwork.exe
```

> 2026-09-23 变更：`powercomm104test` / `PowerComm104Test.exe` 已从本仓库移除，转移至独立仓库，不再构建。

只开发某个入口时可显式指定目标：

```powershell
cmake --build .build/windows-msvc-debug --config Debug --target powercomm104 --parallel 4
cmake --build .build/windows-msvc-debug --config Debug --target powercomm61850 --parallel 4
cmake --build .build/windows-msvc-debug --config Debug --target powercommmodbus --parallel 4
```

也可在配置时通过 `POWERCOMMTOOLS_BUILD_SUITE`、`POWERCOMMTOOLS_BUILD_IEC104_APP`、
`POWERCOMMTOOLS_BUILD_IEC61850_APP` 和 `POWERCOMMTOOLS_BUILD_MODBUS_APP` 分别关闭不需要的
可执行目标。

这些入口共享 `PowerComm.Controls`、`PowerComm.Services` 和 `PowerComm.AppSupport` QML
模块。`powercomm104`、`powercomm61850` 和 `powercommmodbus` 分别只增加 IEC104、IEC61850
和 Modbus 模块；完整工具集宿主与两个辅助工具复用 `PowerCommTools` QML 模块。
因此显式构建某个独立入口不会把其他产品协议模块或完整工具集 QML 模块带入该目标。

Release 与发布：

双击 `install/bin/packagewindows.bat` 可构建并打包完整工作台，在同目录生成
`PowerCommTools_<version>_standalone.exe`。双击生成的 EXE 会打开现有工作台，可分别启动
104、61850、Modbus、103、文件浏览和网络诊断。打包会启用 IEC103，并检查归档包含主程序、
六个子程序和 DWG 解码器；缺少任何一个都会报错，不会产出精简版。请先更新同级
PowerCommFramework 到支持 IEC103 诊断主站的版本（例如 `91c97ff` 或包含该提交的版本）。

双击 `install/bin/package104windows.bat` 或 `install/bin/package61850windows.bat` 可自动构建、
安装并在 `install/bin` 生成对应的 `<App>_<version>_standalone.exe`；打包结束后窗口自动关闭。
构建机需要 CMake、Visual Studio 2022 C++
工具、Qt 6.10 和 7-Zip，以及同级 PowerCommFramework 源码或已安装的框架组件。
该单文件使用对应应用的图标，启动时解压到临时目录。
构建默认使用可用 CPU 数并行，可追加 `-Jobs 8` 调整；默认使用 7-Zip 压缩等级 5，
归档仍会在生成后校验。日常打包双击 `packagewindows.bat`（等级 5）；正式发包双击
`install/bin/packagewindowsrelease.bat`（等级 9，等同于 `packagewindows.bat -CompressionLevel 9`）。
两种方式生成同名 EXE；如需保留两份，请先另存旧包。正式入口仅在本地生成文件，不会自动上传。

在仓库根目录运行下列命令，可用同一批构建和部署后的文件对比 5、9 两档：

```powershell
.\install\bin\packagewindows.bat -CompareCompression
```

该模式校验两个临时 EXE，不生成或替换正式 EXE。结果写到 `install/bin`：
`PowerCommTools_<version>_compression-comparison.txt` 记录完整 EXE 字节数、
压缩耗时（不含构建、部署和校验）及节省比例；
`PowerCommTools_<version>_payload-size.csv` 按解压后的文件大小降序列出相对路径和字节数。

从源码构建并打包时，脚本会检查 `.build/windows-msvc-release` 中记录的 MSVC 编译器、库管理器
和链接器路径。工具路径失效时，脚本会像 `build.bat` 一样重新生成配置，清理旧的目标文件和库后再构建。
重建缓存后，需要重新提供仅保存在原缓存中的自定义 CMake 选项。

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
cmake --install .build/windows-msvc-release --config Release
powershell -ExecutionPolicy Bypass -File packaging/package_windows.ps1
```

交付单个可执行文件时，可用 `-App` 选择入口（默认 `PowerCommTools`）：

```powershell
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1 -App PowerCommTools
powershell -ExecutionPolicy Bypass -File packaging/package_standalone_windows.ps1 -App PowerComm104
```

脚本从 `install/windows-msvc-release` 收集该程序的 Qt/QML、插件、传递 DLL 与 VC 运行库，
输出 `dist/<App>_<version>_standalone.exe`。该文件运行时会把内部运行目录临时解压后启动
程序，退出后由 SFX 清理；Windows 无法直接从单个 PE 文件内加载 Qt DLL，因此这里的“单文件”
是自解压交付方式。SFX 模块随仓库提供（`packaging/tools/7zSD.sfx`，来源与许可证见
[该目录说明](../packaging/tools/README.md)），可由 `-SfxModule <path>` 覆盖为其他版本。
需要重新构建并安装 Release 时追加 `-Build`。

即使配置时启用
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

确保 Qt 6.10+、CMake 3.22+ 和 Ninja 可用。若 Qt 启用了 xcb 支持，还需安装
libxcb 开发文件（Ubuntu 为 `libxcb1-dev`）。窗口外壳使用发行版提供的 X.Org libxcb
（版本随系统，MIT 许可，无本地修改）。
Linux 桌面运行还需要 Qt xcb 插件的系统依赖；Ubuntu 缺少 `libxcb-cursor.so.0` 时安装
`libxcb-cursor0`。脚本会在安装后检查 xcb 插件是否还有缺失的共享库。

在仓库根目录执行本地 Release 构建与安装：

```bash
sh install/bin/build.sh
```

脚本使用 `.build/linux-local-release`，将启用的程序安装到 `install/bin`。默认并行编译 4 个任务，
可通过 `BUILD_JOBS` 调整。如果 Qt 安装在 `~/Qt/6.10*/gcc_64`，脚本会自动查找；其他位置
请设置 `CMAKE_PREFIX_PATH`。

按预设分别构建和安装时：

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
cmake --install .build/linux-debug
```

## GitLab CI 持续集成

仓库根目录的 `.gitlab-ci.yml` 定义了推送到 `main` 分支后的自动发布流程：

- `build_linux`：在带 `qt5-ubuntu20` 标签的 Runner 上执行 Qt 6 Release 构建，
  复用 pointmatchguide 的 `local/qt-builder:6.10.3-pointmatchguide-ubuntu20.04` 镜像。
  编译前检查待打包的 Qt 插件和 QML 模块是否存在缺失的动态依赖；
  [CI 构建脚本](../packaging/gitlablinuxbuild.sh) 在每次作业的临时目录获取 PowerCommFramework，
  默认检出构建脚本中固定的完整 Framework 提交（不跟随分支最新提交）。
  用 Ninja 编译 `powercomm104`、`powercomm61850` 和 `powercommmodbus`，安装到临时前缀。不会清理仓库中的
  `install/`、本地构建目录或相邻的 Framework 工作树；
  `packaging/packagerunlinux.sh` 分别收集各程序的 Qt、QML 和共享库依赖，生成
  `PowerComm104_<版本>.run`、`PowerComm61850_<版本>.run` 和 `PowerCommModbus_<版本>.run`，
  用 Xvfb 检查各包能显示并关闭主窗口。这些包和 `build-metadata.json` 保存在
  `package/<流水线 ID>/`，作业产物保留 7 天。Modbus 包仅保留在构建产物，不自动上传。
  元数据记录产品版本、工具仓库和 Framework 的实际提交，供复核使用；源码版本可追溯不代表二进制逐字节一致。
- `publish_to_nextcloud`：将两份发布包分别上传到 `NEXTCLOUD_DAV_URL` 下的
  `104测试工具` 和 `61850测试工具` 子目录。这两个 Nextcloud 目录须事先存在。

`NEXTCLOUD_PASSWORD`（上传密码）、`GITLAB_DEPENDENCY_USER` 与
`GITLAB_DEPENDENCY_PASSWORD`（框架依赖克隆凭据）由 GitLab Runner 的
`config.toml` `environment` 注入，无需在项目 Settings → CI/CD → Variables 中重复配置。
认证方式与公开的 WebDAV 地址与 pointmatchguide 保持一致。

`.run` 是自解压程序，执行前使用 `chmod +x` 赋予权限；它在临时目录解压、启动并在退出后清理。
Qt、QML、ICU、XCB/XKB 和所需的非系统库随包提供；glibc、图形驱动和桌面服务仍由目标系统提供。
发布包基于 CI 的 Ubuntu 20.04 构建环境，跨发行版兼容性需要在目标机验证。

`packaging/package_linux.sh` 同时用于本地发布：消费 `install/` 目录中已安装的 Release
可执行文件，将其与通过 `ldd` 收集的 Qt/PowerCommCore 共享库、Qt 插件与 QML 模块打包为
自包含的 tar.gz，并生成带 `LD_LIBRARY_PATH` / `QT_PLUGIN_PATH` / `QML2_IMPORT_PATH` 的
启动脚本。本地验证时可显式执行：

```bash
bash packaging/package_linux.sh install/linux-release dist
```

## 输出目录

- `.build/<preset>`：编译中间文件；
- `install/<preset>`：安装后的可运行目录；
- `install/bin`：本地脚本 `build.sh` 和安装后的可执行文件；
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
链路健壮性压力与长稳由 `iec104robustnesstest` 目标和 `iec104robustness` 用例承载；
测试规模与环境变量以测试源码为准。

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


### 套件启动台

从同一套安装目录启动 `PowerCommTools`。工作台从安装目录打开 104、61850、Modbus、文件浏览和网络调试，
套件发布包必须把五个子程序放在同一可执行目录。IEC 103 卡片仍显示「后续接入」，不会启动子程序。
单协议发布包仍直接打开其独立程序。
如需旧式左导航页面，可使用 `PowerCommTools --classic`。工作台不会关闭从其他入口独立打开的工具。

在已设置 `POWERCOMMTOOLS_BUILD_TESTS=ON` 的构建目录中，可在隔离的 X11 会话里复核工作台
（需要 Xvfb、XTest、xauth、xwininfo、xprop 和 Python 3）：

```sh
cmake --build .build/workbench-check --target powercommtools --parallel 4
ctest --test-dir .build/workbench-check -R '^workbenchlauncherlifecycle$' --output-on-failure --no-tests=error
```

该测试打开可用工具的独立窗口、检查重复启动、单工具关闭与退出确认，并用隔离进程覆盖未保存内容的退出阻止；
不会连接设备。Windows 任务栏分组和前台激活需在 Windows 实机复验。
