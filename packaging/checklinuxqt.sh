#!/usr/bin/env bash
# Check every SDK plugin selected for .run packaging before starting the build.
set -euo pipefail
script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(dirname "$script_dir")"
source "$script_dir/linuxdependencies.sh"
qmake="$(command -v qmake6 || command -v qmake || true)"
[ -n "$qmake" ] || { echo '错误：未找到 Qt qmake' >&2; exit 1; }
qt_prefix="$(realpath -e -- "$("$qmake" -query QT_INSTALL_PREFIX)")"
qt_lib="$(realpath -e -- "$("$qmake" -query QT_INSTALL_LIBS)")"
qt_plugins="$(realpath -e -- "$("$qmake" -query QT_INSTALL_PLUGINS)")"
qt_qml="$(realpath -e -- "$("$qmake" -query QT_INSTALL_QML)")"
scanner="$("$qmake" -query QT_INSTALL_LIBEXECS)/qmlimportscanner"
[ -x "$scanner" ] || scanner="$("$qmake" -query QT_INSTALL_BINS)/qmlimportscanner"
[ -x "$scanner" ] || { echo '错误：未找到 qmlimportscanner' >&2; exit 1; }
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/lib" "$work/qml"
for app in 104 61850; do
    roots=(--qml-root "$root/src/qml" --qml-root "$root/src/services" --qml-root "$root/src/app/powercomm$app" --qml-root "$root/src/modules/iec$app")
    if [ "$app" = 61850 ]; then roots+=(--qml-root "$root/src/modules/fileanalysis"); fi
    python3 "$script_dir/linuxqmlimports.py" --scanner "$scanner" --qt-prefix "$qt_prefix" --qt-qml "$qt_qml" "${roots[@]}" --destination "$work/qml"
done
for plugin in platforms/libqxcb.so imageformats/libqsvg.so iconengines/libqsvgicon.so; do
    [ -f "$qt_plugins/$plugin" ] || { echo "错误：Qt 缺少必需插件：$plugin" >&2; exit 1; }
done
shopt -s nullglob
plugins=("$qt_plugins"/platforms/libqxcb.so "$qt_plugins"/imageformats/libqsvg.so "$qt_plugins"/iconengines/libqsvgicon.so
    "$qt_plugins"/platforms/libqoffscreen.so "$qt_plugins"/platforms/libqminimal.so
    "$qt_plugins"/xcbglintegrations/*.so "$qt_plugins"/imageformats/*.so
    "$qt_plugins"/platforminputcontexts/*.so "$qt_plugins"/tls/*.so)
find "$work/qml" -type f -name '*.so*' -print0 > "$work/qml-plugins"
while IFS= read -r -d '' plugin; do plugins+=("$plugin"); done < "$work/qml-plugins"
for plugin in "${plugins[@]}"; do
    [ -f "$plugin" ] || continue
    linux_dependency_report "$plugin" "$work/lib" "$qt_lib" >/dev/null
done
echo 'Qt 插件和 QML 模块的依赖检查通过'
