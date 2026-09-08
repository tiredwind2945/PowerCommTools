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

本机 Qt 路径会自动回退到 `C:/Qt/6.10.3/msvc2022_64`。其他机器通过
`-DCMAKE_PREFIX_PATH=<Qt目录>` 或用户级 CMake preset 指定，不提交绝对路径配置。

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

`applicationnavigation` 验证页面装配和首页导航，不创建主窗口或启动主程序。
应用与这些测试链接同一组模块静态库；模块依赖与 QML 注册边界见架构说明。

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
