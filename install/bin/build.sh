#!/bin/sh
set -eu

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
build_dir="$project_dir/.build/linux-local-release"
install_dir="$project_dir/install"

if [ "$(uname -s)" != Linux ]; then
    echo "此脚本仅用于 Linux 构建。" >&2
    exit 1
fi

# When Qt is installed with the official installer, its CMake files may not
# be on the default search path. An explicit CMAKE_PREFIX_PATH takes priority.
if [ -z "${CMAKE_PREFIX_PATH:-}" ]; then
    for candidate in "$HOME"/Qt/6.10*/gcc_64; do
        if [ -f "$candidate/lib/cmake/Qt6/Qt6Config.cmake" ]; then
            CMAKE_PREFIX_PATH=$candidate
        fi
    done
    if [ -n "${CMAKE_PREFIX_PATH:-}" ]; then
        export CMAKE_PREFIX_PATH
    fi
fi

cmake -S "$project_dir" -B "$build_dir" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$install_dir"
cmake --build "$build_dir" \
    --target powercommtools powercomm104 powercomm61850 powercommmodbus dwg2dxf \
    --parallel "${BUILD_JOBS:-4}"
cmake --install "$build_dir" --prefix "$install_dir"

for app in PowerCommTools PowerComm104 PowerComm61850 PowerCommModbus; do
    if [ ! -x "$install_dir/bin/$app" ]; then
        echo "安装失败：缺少 $install_dir/bin/$app" >&2
        exit 1
    fi
done

platform_plugin="$install_dir/plugins/platforms/libqxcb.so"
if [ -f "$platform_plugin" ]; then
    missing_libs=$(ldd "$platform_plugin" | awk '/=> not found/ { print $1 }' | sort -u)
    if [ -n "$missing_libs" ]; then
        echo "Qt xcb 平台插件缺少运行库：" >&2
        echo "$missing_libs" >&2
        case "$missing_libs" in
            *libxcb-cursor.so.0*)
                echo "Ubuntu 可执行：sudo apt install libxcb-cursor0" >&2 ;;
        esac
        exit 1
    fi
fi

echo "安装完成：$install_dir/bin"
