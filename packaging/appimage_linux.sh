#!/usr/bin/env bash
# 用法: appimage_linux.sh <package_root> <output_dir> [icons_dir]
# 将 package_linux.sh（PACKAGE_NO_TARBALL=1）生成的散件包转换为自包含 AppImage。
# 依赖: appimagetool（Architecture 固定 x86_64，见 CI 镜像封装的 appimagetool 包装脚本）。
set -euo pipefail

package_root="${1:?用法: $0 <package_root> <output_dir> [icons_dir]}"
output_dir="${2:?用法: $0 <package_root> <output_dir> [icons_dir]}"
icons_dir="${3:-$(cd "$(dirname "$0")/../src/resources/icons" && pwd)}"

version="$(basename "$package_root" | sed 's/^PowerCommTools_//; s/_linux_x64$//')"
version="${version:-0.1.0}"

apps=("PowerCommTools" "PowerComm104" "PowerComm61850" "PowerCommModbus" "PowerComm103")
work_dir="$output_dir/.appimage-build"

for d in bin lib plugins Qml; do
    [ -d "$package_root/$d" ] || { echo "缺少打包目录：$package_root/$d" >&2; exit 1; }
done
if ! command -v appimagetool >/dev/null 2>&1; then
    echo "未找到 appimagetool，请安装 AppImageKit 工具" >&2
    exit 1
fi

rm -rf "$work_dir"
mkdir -p "$work_dir"

built=0
for app in "${apps[@]}"; do
    [ -x "$package_root/bin/$app" ] || continue
    app_dir="$work_dir/$app.AppDir"
    mkdir -p "$app_dir/usr/bin" "$app_dir/usr/lib"
    cp "$package_root/bin/$app" "$app_dir/usr/bin/"
    if [ "$app" = "PowerCommTools" ]; then
        for child in PowerComm104 PowerComm61850 PowerCommModbus PowerCommFiles PowerCommNetwork; do
            [ -x "$package_root/bin/$child" ] || {
                echo "工作台 AppImage 缺少 $child" >&2; exit 1;
            }
            cp "$package_root/bin/$child" "$app_dir/usr/bin/"
        done
        if [ -x "$package_root/bin/PowerComm103" ]; then
            cp "$package_root/bin/PowerComm103" "$app_dir/usr/bin/"
        fi
    fi
    cp -r "$package_root/lib/." "$app_dir/usr/lib/"
    cp -r "$package_root/plugins" "$app_dir/usr/"
    cp -r "$package_root/Qml" "$app_dir/usr/qml"
    if [ "$app" = "PowerCommTools" ] && [ -d "$package_root/libexec" ]; then
        cp -r "$package_root/libexec" "$app_dir/usr/"
    fi

    cat > "$app_dir/AppRun" <<EOF
#!/usr/bin/env bash
export LD_LIBRARY_PATH="\${APPDIR}/usr/lib\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="\${APPDIR}/usr/plugins"
export QML2_IMPORT_PATH="\${APPDIR}/usr/qml"
exec "\${APPDIR}/usr/bin/$app" "\$@"
EOF
    chmod +x "$app_dir/AppRun"

    cat > "$app_dir/$app.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=$app
Comment=PowerComm $app
Exec=$app
Icon=$app
Categories=Development;Qt;Utility;
Terminal=false
X-AppImage-Version=$version
EOF

    icon_base="$(echo "$app" | tr '[:upper:]' '[:lower:]')"
    icon_file=""
    for cand in "$icons_dir/$icon_base.png" "$icons_dir/$app.png" "$icons_dir/app.png"; do
        if [ -f "$cand" ]; then icon_file="$cand"; break; fi
    done
    if [ -n "$icon_file" ]; then
        cp "$icon_file" "$app_dir/$app.png"
    else
        echo "警告：未找到 $app 的图标，AppImage 将缺少图标" >&2
    fi

    out_file="$output_dir/$app-$version-x86_64.AppImage"
    echo "== 生成 $out_file"
    appimagetool "$app_dir" "$out_file" >/dev/null
    [ -s "$out_file" ] || { echo "生成失败：$out_file 为空" >&2; exit 1; }
    built=$((built + 1))
done

rm -rf "$work_dir"
[ "$built" -gt 0 ] || { echo "未生成任何 AppImage" >&2; exit 1; }
echo "AppImage 已生成："
ls -lh "$output_dir"/*-x86_64.AppImage
