# 构建说明

## Windows

本机推荐 Qt 6.10.0 + MSVC 2022 x64：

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

本机 Qt 路径会自动回退到 `C:/Qt/6.10.0/msvc2022_64`。其他机器通过
`-DCMAKE_PREFIX_PATH=<Qt目录>` 或用户级 CMake preset 指定，不提交绝对路径配置。

## Linux

确保 Qt 6.5+、CMake 3.22+ 和 Ninja 可用，并让 `CMAKE_PREFIX_PATH` 指向 Qt：

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
cmake --install .build/linux-debug
```

## 输出目录

- `.build/<preset>`：编译中间文件；
- `install/<preset>`：安装后的可运行目录；
- `dist/`：部署目录和最终压缩包。
