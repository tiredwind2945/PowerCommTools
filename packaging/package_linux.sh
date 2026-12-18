#!/usr/bin/env bash
# 用法: package_linux.sh <install_dir> <output_dir>
# 示例: package_linux.sh install/linux-release dist
set -euo pipefail

install_dir="${1:?用法: $0 <install_dir> <output_dir>}"
output_dir="${2:?用法: $0 <install_dir> <output_dir>}"

version="${PACKAGE_VERSION:-0.1.0}"
package_name="PowerCommTools_${version}_linux_x64"
package_root="$output_dir/$package_name"

# Except for 103, these entries are needed for a complete suite package.
suite_apps=("PowerCommTools" "PowerComm104" "PowerComm61850" "PowerCommModbus" "PowerCommFiles" "PowerCommNetwork")
apps=("${suite_apps[@]}")
if [ -x "$install_dir/bin/PowerComm103" ]; then
    apps+=("PowerComm103")
fi

found_app=0
for app in "${apps[@]}"; do
    if [ -x "$install_dir/bin/$app" ]; then found_app=1; break; fi
done
if [ "$found_app" -eq 0 ]; then
    echo "未找到已安装的 Release 程序：$install_dir/bin" >&2
    echo "请先构建并执行 cmake --install --prefix $install_dir。" >&2
    exit 1
fi

# A suite must ship every launchable entry alongside the workbench.
if [ -x "$install_dir/bin/PowerCommTools" ]; then
    for app in "${suite_apps[@]}"; do
        [ -x "$install_dir/bin/$app" ] || {
            echo "工作台发布包缺少 $app；请安装完整工具集。" >&2
            exit 1
        }
    done
fi

qmake_bin="$(command -v qmake6 || command -v qmake || true)"
qt_plugin_dir=""
qt_qml_dir=""
qt_lib_dir=""
if [ -n "$qmake_bin" ]; then
    qt_plugin_dir="$("$qmake_bin" -query QT_INSTALL_PLUGINS 2>/dev/null || true)"
    qt_qml_dir="$("$qmake_bin" -query QT_INSTALL_QML 2>/dev/null || true)"
    qt_lib_dir="$("$qmake_bin" -query QT_INSTALL_LIBS 2>/dev/null || true)"
fi

TOTAL_LIBS=()
# 收集可执行文件依赖的共享库（Qt6、PowerCommCore 及其他非系统库）。
# 显式通过 LD_LIBRARY_PATH 带上 Qt 库目录：安装后的可执行文件 RPATH 通常只含 $ORIGIN，
# 不带路径时 ldd 解析不到 Qt，会静默漏掉 Qt 与 ICU 等运行时库。
collect_libs() {
    local binary="$1"
    while IFS= read -r line; do
        case "$line" in
            *" => "*)
                local lib_path="${line#* => }"
                lib_path="${lib_path%% *}"
                local lib_name="$(basename "$lib_path")"
                case "$lib_name" in
                    libstdc++*|libgcc_s*|libc.so*|libm.so*|libdl.so*|libpthread.so*|librt.so*)
                        continue ;;
                esac
                if [ -f "$lib_path" ]; then
                    TOTAL_LIBS+=("$lib_path")
                fi
                ;;
        esac
    done < <(LD_LIBRARY_PATH="$package_root/lib:$install_dir/lib:${qt_lib_dir:+$qt_lib_dir:}${LD_LIBRARY_PATH:-}" ldd "$binary" 2>/dev/null || true)
}

rm -rf "$package_root"
mkdir -p "$package_root"/{bin,lib,plugins,Qml}

for app in "${apps[@]}"; do
    if [ -x "$install_dir/bin/$app" ]; then
        cp "$install_dir/bin/$app" "$package_root/bin/"
        collect_libs "$package_root/bin/$app"
    fi
done

for lib_path in "${TOTAL_LIBS[@]:-}"; do
    lib_name="$(basename "$lib_path")"
    if [ ! -f "$package_root/lib/$lib_name" ]; then
        cp -L "$lib_path" "$package_root/lib/"
    fi
done

# Qt 插件：install 部署的优先，再从 Qt 安装目录补齐缺失的平台插件
# （offscreen/minimal/vnc 等便于无头或远程环境运行，且 libqoffscreen 等只在 Qt 安装目录）
plugin_src_dirs=("$install_dir/plugins")
if [ -n "$qt_plugin_dir" ] && [ -d "$qt_plugin_dir" ]; then
    plugin_src_dirs+=("$qt_plugin_dir")
fi
for plugin_sub in platforms imageformats iconengines generic styles tls xcbglintegrations wayland-shell-integration; do
    for src_dir in "${plugin_src_dirs[@]}"; do
        if [ -d "$src_dir/$plugin_sub" ]; then
            mkdir -p "$package_root/plugins/$plugin_sub"
            cp -rn "$src_dir/$plugin_sub"/. "$package_root/plugins/$plugin_sub/" 2>/dev/null || true
        fi
    done
done

# QML 模块：先复制安装目录中部署的模块，再从 Qt 安装目录补齐缺失的运行时模块
qml_candidates=("$install_dir/qml")
if [ -n "$qt_qml_dir" ] && [ -d "$qt_qml_dir" ]; then
    qml_candidates+=("$qt_qml_dir")
fi
for src_dir in "${qml_candidates[@]}"; do
    [ -d "$src_dir" ] || continue
    for sub in "$src_dir"/*; do
        [ -d "$sub" ] || continue
        rel="$(basename "$sub")"
        rm -rf "$package_root/Qml/$rel"
        cp -r "$sub" "$package_root/Qml/"
    done
done
# 有一级命名空间选择性地被安装目录覆盖后，再补齐更深层 Qt 模块（如 QtQuick/Controls）
for src_dir in "${qml_candidates[@]}"; do
    [ -d "$src_dir" ] || continue
    for sub in "$src_dir"/*; do
        [ -d "$sub" ] || continue
        rel="$(basename "$sub")"
        for deep in "$sub"/*; do
            [ -d "$deep" ] || continue
            rel_deep="$rel/$(basename "$deep")"
            if [ ! -e "$package_root/Qml/$rel_deep" ]; then
                mkdir -p "$package_root/Qml/$rel"
                cp -r "$deep" "$package_root/Qml/$rel_deep"
            fi
        done
    done
done

# Qt 的平台、图标和 QML 插件由运行时加载，不能只扫描可执行文件。
# 在插件就位后再收集依赖。优先扫描 Qt 部署清单，避免为未用的
# QML 补充模块打包 WebEngine 等大型可选依赖。
qml_dependency_root="$install_dir/qml"
if [ ! -d "$qml_dependency_root" ]; then
    qml_dependency_root="$package_root/Qml"
fi
mapfile -d '' runtime_plugins < <(
    find "$package_root/plugins" "$qml_dependency_root" -type f -name '*.so' -print0
)
for plugin in "${runtime_plugins[@]}"; do
    collect_libs "$plugin"
done
for lib_path in "${TOTAL_LIBS[@]}"; do
    lib_name="$(basename "$lib_path")"
    if [ ! -f "$package_root/lib/$lib_name" ]; then
        cp -L "$lib_path" "$package_root/lib/"
    fi
done

# LibreDWG 运行时（主程序文件分析使用）
if [ -d "$install_dir/libexec/libredwg" ]; then
    mkdir -p "$package_root/libexec/libredwg"
    cp -r "$install_dir/libexec/libredwg/." "$package_root/libexec/libredwg/"
fi

# 为已构建的应用生成启动脚本（设置库与插件路径）
for app in "${apps[@]}"; do
    [ -x "$package_root/bin/$app" ] || continue
    if [ "$app" = "PowerCommTools" ]; then
        launcher="$package_root/run.sh"
    else
        launcher="$package_root/run_${app#PowerComm}.sh"
    fi
    cat > "$launcher" << EOF
#!/usr/bin/env bash
SCRIPT_DIR="\$(cd "\$(dirname "\$0")" && pwd)"
export LD_LIBRARY_PATH="\$SCRIPT_DIR/lib:\${LD_LIBRARY_PATH:-}"
export QT_PLUGIN_PATH="\$SCRIPT_DIR/plugins"
export QML2_IMPORT_PATH="\$SCRIPT_DIR/Qml"
exec "\$SCRIPT_DIR/bin/$app" "\$@"
EOF
    chmod +x "$launcher"
done

# 打包为 tar.gz（设置 PACKAGE_NO_TARBALL=1 时保留散件目录，供 AppImage 等后续处理）
if [ "${PACKAGE_NO_TARBALL:-0}" != "1" ]; then
    tar -czf "$output_dir/$package_name.tar.gz" -C "$output_dir" "$package_name"
    rm -rf "$package_root"
    echo "发布包已生成：$output_dir/$package_name.tar.gz"
else
    echo "散件包目录已生成（未打包 tar.gz）：$package_root"
fi
