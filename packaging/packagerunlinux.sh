#!/usr/bin/env bash
# Package the installed workbench or one protocol application as a Linux archive.
set -euo pipefail
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(dirname "$script_dir")"
source "$script_dir/linuxdependencies.sh"
fail() { echo "错误：$*" >&2; exit 1; }
[ "$#" = 4 ] || fail "用法：$0 <install_dir> <output_dir> <PowerCommTools|PowerComm104|PowerComm61850|PowerCommModbus|PowerComm103> <version>"
install_dir="$(realpath -e -- "$1")"
mkdir -p -- "$2"
output_dir="$(realpath -e -- "$2")"
app="$3" version="$4"
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || fail "无效版本：$version"
executables=("bin/$app")
case "$app" in
    PowerCommTools)
        executables+=(bin/PowerComm104 bin/PowerComm61850 bin/PowerCommModbus bin/PowerComm103
                      bin/PowerCommFiles bin/PowerCommNetwork libexec/libredwg/dwg2dxf) ;;
    PowerComm104|PowerComm61850|PowerCommModbus|PowerComm103) ;;
    *) fail "不支持的程序：$app" ;;
esac
for executable in "${executables[@]}"; do
    [[ -f "$install_dir/$executable" && -x "$install_dir/$executable" ]] || fail "缺少可执行程序：$install_dir/$executable"
done
qmake="$(command -v qmake6 || command -v qmake || true)"
[ -n "$qmake" ] || fail "未找到 Qt qmake"
qt_prefix="$(realpath -e -- "$("$qmake" -query QT_INSTALL_PREFIX)")"
qt_lib="$(realpath -e -- "$("$qmake" -query QT_INSTALL_LIBS)")"
qt_plugins="$(realpath -e -- "$("$qmake" -query QT_INSTALL_PLUGINS)")"
qt_qml="$(realpath -e -- "$("$qmake" -query QT_INSTALL_QML)")"
scanner="$("$qmake" -query QT_INSTALL_LIBEXECS)/qmlimportscanner"
[ -x "$scanner" ] || scanner="$("$qmake" -query QT_INSTALL_BINS)/qmlimportscanner"
[ -x "$scanner" ] || fail "未找到 qmlimportscanner"
work="$(mktemp -d "$output_dir/.powercomm-run.XXXXXX")"
trap 'rm -rf -- "$work"' EXIT
bundle="$work/bundle"
mkdir -p "$bundle/bin/plugins" "$bundle/bin/qml"
for executable in "${executables[@]}"; do
    mkdir -p "$bundle/${executable%/*}"
    cp -- "$install_dir/$executable" "$bundle/$executable"
    collect_application_runtime "$install_dir/$executable" "$bundle/bin" "$qt_lib"
done
qml_roots=(--qml-root "$root/src/qml" --qml-root "$root/src/services")
case "$app" in
    PowerCommTools)
        qml_roots=(--qml-root "$root/src") ;;
    PowerComm104)
        qml_roots+=(--qml-root "$root/src/app/powercomm104" --qml-root "$root/src/modules/iec104") ;;
    PowerComm61850)
        qml_roots+=(--qml-root "$root/src/app/powercomm61850" --qml-root "$root/src/modules/iec61850" --qml-root "$root/src/modules/fileanalysis") ;;
    PowerCommModbus)
        qml_roots+=(--qml-root "$root/src/app/powercommmodbus" --qml-root "$root/src/modules/modbus") ;;
    PowerComm103)
        qml_roots+=(--qml-root "$root/src/app/powercomm103" --qml-root "$root/src/modules/iec103") ;;
esac
python3 "$script_dir/linuxqmlimports.py" --scanner "$scanner" --qt-prefix "$qt_prefix" --qt-qml "$qt_qml" "${qml_roots[@]}" --destination "$bundle/bin/qml"
for plugin in platforms/libqxcb.so imageformats/libqsvg.so iconengines/libqsvgicon.so; do
    [ -f "$qt_plugins/$plugin" ] || fail "Qt 缺少必需插件：$plugin"
    mkdir -p "$bundle/bin/plugins/$(dirname "$plugin")"
    cp -L -- "$qt_plugins/$plugin" "$bundle/bin/plugins/$plugin"
done
shopt -s nullglob
for plugin in "$qt_plugins"/platforms/libqoffscreen.so "$qt_plugins"/platforms/libqminimal.so \
    "$qt_plugins"/xcbglintegrations/*.so "$qt_plugins"/imageformats/*.so \
    "$qt_plugins"/platforminputcontexts/*.so "$qt_plugins"/tls/*.so; do
    [ -f "$plugin" ] || continue
    sub="$(basename "$(dirname "$plugin")")"
    mkdir -p "$bundle/bin/plugins/$sub"
    cp -L -- "$plugin" "$bundle/bin/plugins/$sub/"
done
find "$bundle/bin/plugins" "$bundle/bin/qml" -type f -name '*.so*' -print0 > "$work/plugins"
while IFS= read -r -d '' plugin; do collect_runtime_dependencies "$plugin" "$bundle/bin" "$qt_lib"; done < "$work/plugins"
for executable in "${executables[@]}"; do
    validate_runtime_bundle "$bundle/$executable" "$bundle/bin"
done
find "$bundle/bin" -type f -name '*.so*' -print0 > "$work/runtime"
while IFS= read -r -d '' file; do validate_runtime_bundle "$file" "$bundle/bin"; done < "$work/runtime"
cat > "$bundle/bin/qt.conf" <<'EOF'
[Paths]
Prefix=.
Plugins=plugins
QmlImports=qml
EOF
cat > "$bundle/run.sh" <<EOF
#!/usr/bin/env bash
set -euo pipefail
root="\$(cd "\$(dirname "\${BASH_SOURCE[0]}")" && pwd)"
export LD_LIBRARY_PATH="\$root/bin"
export QT_PLUGIN_PATH="\$root/bin/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="\$root/bin/plugins/platforms"
export QML_IMPORT_PATH="\$root/bin/qml"
export QML2_IMPORT_PATH="\$root/bin/qml"
cd "\$root/bin"
exec ./"$app" "\$@"
EOF
chmod +x "$bundle/run.sh"
launcher="$work/${app}_${version}.run"
cat > "$launcher" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
archive_line="$(awk '/^__ARCHIVE_BELOW__$/ {print NR+1;exit}' "$0")"
[ -n "$archive_line" ] || { echo "无效发布包" >&2; exit 1; }
package_temp="$(mktemp -d "${TMPDIR:-/tmp}/powercomm_XXXXXX")"
trap 'rm -rf -- "$package_temp"' EXIT
tail -n +"$archive_line" "$0" | tar xz -C "$package_temp"
# 新开的独立服务端也使用本次解压的 Qt 插件。只等待本目录登记的程序，防止 PID 复用。
children="$package_temp/bin/powercomm-detached.pids"
if [ -x "$package_temp/bin/PowerComm104" ]; then
    : > "$children"
fi
status=0
"$package_temp/run.sh" "$@" || status=$?
if [ -f "$children" ]; then
    while read -r pid; do
        [[ "$pid" =~ ^[0-9]+$ ]] || continue
        while [ "/proc/$pid/exe" -ef "$package_temp/bin/PowerComm104" ]; do
            sleep 0.25
        done
    done < "$children"
fi
exit "$status"
__ARCHIVE_BELOW__
EOF
tar -C "$bundle" -czf "$work/archive.tar.gz" .
cat "$work/archive.tar.gz" >> "$launcher"
chmod +x "$launcher"
[ ! -L "$output_dir/${app}_${version}.run" ] || fail "输出文件是符号链接"
mv -f -- "$launcher" "$output_dir/${app}_${version}.run"
echo "已生成 $output_dir/${app}_${version}.run"
