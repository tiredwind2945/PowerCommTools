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

Release 与发布：

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
cmake --install .build/windows-msvc-release --config Release
powershell -ExecutionPolicy Bypass -File packaging/package_windows.ps1
```

项目的 Build Preset 默认只构建 `powercommtools` 主程序及其必要依赖。即使配置时启用
`POWERCOMMTOOLS_BUILD_TESTS=ON`，普通的默认构建也不会自动生成测试程序；测试必须按下文
显式指定目标构建和运行。

本机 Qt 路径会自动回退到 `C:/Qt/6.10.3/msvc2022_64`。其他机器通过
`-DCMAKE_PREFIX_PATH=<Qt目录>` 或用户级 CMake preset 指定，不提交绝对路径配置。

进程日志依赖 PowerCommPlatform 的 Logging 组件。开发环境默认从同级
`../powercomm-platform` 源码树构建，也可通过 `POWERCOMMPLATFORM_SOURCE_DIR` 指定其他源码
位置；源码不存在时，CMake 使用 `find_package(PowerCommPlatform COMPONENTS Logging)`
消费预先安装的平台包。

DWG 浏览需要开源的 GNU LibreDWG `dwg2dxf`（已验证 0.13.4）。开发时把它加入 `PATH`，
或设置环境变量 `POWERCOMM_LIBREDWG_DWG2DXF` 为可执行文件完整路径。发布包通过下面的
CMake 参数把官方运行时及其 DLL 安装到 `libexec/libredwg`：

```powershell
cmake --preset windows-msvc-release -DPOWERCOMM_LIBREDWG_RUNTIME_DIR=<LibreDWG运行时目录>
```

`packaging/package_windows.ps1` 在安装目录没有该运行时时，会从 LibreDWG 官方 GitHub
Release 下载固定版本，并校验 SHA-256；发布包同时携带对应源码归档。可用脚本参数
`-LibreDwgRuntimeDir` 指定已准备的官方运行时，避免重复下载。依赖来源、许可证和分发要求记录在
[`third_party/libredwg/README.md`](../third_party/libredwg/README.md)。

## Linux

确保 Qt 6.10+、CMake 3.22+ 和 Ninja 可用，并让 `CMAKE_PREFIX_PATH` 指向 Qt：

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
cmake --install .build/linux-debug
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
