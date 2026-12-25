#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
export TEST_QT="$work/qt"
mkdir -p "$work/install/bin" "$work/out" "$work/tools" "$TEST_QT"/{bin,lib,libexec,qml,plugins/platforms,plugins/imageformats,plugins/iconengines}
for app in PowerComm104 PowerComm61850 PowerCommModbus PowerComm103; do
    printf '#!/usr/bin/env bash\nprintf "%%s:%%s\\n" "$(basename "$0")" "$*"\n' > "$work/install/bin/$app"
    chmod +x "$work/install/bin/$app"
done
for plugin in platforms/libqxcb.so imageformats/libqsvg.so iconengines/libqsvgicon.so; do
    : > "$TEST_QT/plugins/$plugin"
done
cat > "$work/tools/qmake6" <<'EOF'
#!/usr/bin/env bash
case "$2" in
 QT_INSTALL_PREFIX) echo "$TEST_QT";; QT_INSTALL_LIBS) echo "$TEST_QT/lib";;
 QT_INSTALL_PLUGINS) echo "$TEST_QT/plugins";; QT_INSTALL_QML) echo "$TEST_QT/qml";;
 QT_INSTALL_LIBEXECS) echo "$TEST_QT/libexec";; QT_INSTALL_BINS) echo "$TEST_QT/bin";;
 *) exit 1;;
esac
EOF
cat > "$work/tools/ldd" <<'EOF'
#!/usr/bin/env bash
if [ "${TEST_MISSING:-0}" = 1 ] || [ "${TEST_MISSING_FOR:-}" = "${1##*/}" ]; then
    echo 'libmissing.so => not found'; exit 0
fi
if [ -n "${TEST_ICU_LIBRARY:-}" ]; then echo "libicui18n.so.66 => $TEST_ICU_LIBRARY (0x1)"; exit 0; fi
if [ -n "${TEST_QT_LIBRARY:-}" ]; then echo "libQt6Core.so.6 => $TEST_QT_LIBRARY (0x1)"; exit 0; fi
echo 'libc.so.6 => /usr/lib/libc.so.6 (0x1)'
EOF
cat > "$work/tools/python3" <<'EOF'
#!/usr/bin/env bash
exit 0
EOF
printf '#!/usr/bin/env bash\nexit 0\n' > "$TEST_QT/libexec/qmlimportscanner"
chmod +x "$work/tools/"* "$TEST_QT/libexec/qmlimportscanner"
export PATH="$work/tools:$PATH"
# Exercise installed Qt copies, SDK originals, and incompatible/missing SDK
# libraries through the actual dependency collector.
source "$root/packaging/linuxdependencies.sh"
mkdir -p "$work/install/lib" "$work/collected" "$work/other"
for name in libicui18n.so.66 libicuuc.so.66 libicudata.so.66; do
    linux_bundled_dependency "$name" "/usr/lib/x86_64-linux-gnu/$name"
    linux_bundled_dependency "$name" "/lib/x86_64-linux-gnu/$name"
done
printf 'ICU runtime' > "$work/collected/libicui18n.so.66"
TEST_ICU_LIBRARY="$work/collected/libicui18n.so.66" validate_runtime_bundle "$work/install/bin/PowerComm104" "$work/collected"
if TEST_ICU_LIBRARY=/usr/lib/x86_64-linux-gnu/libicui18n.so.66 validate_runtime_bundle "$work/install/bin/PowerComm104" "$work/collected"; then exit 1; fi
printf 'matching Qt library' > "$TEST_QT/lib/libQt6Core.so.6"
cp "$TEST_QT/lib/libQt6Core.so.6" "$work/install/lib/libQt6Core.so.6"
export TEST_QT_LIBRARY="$work/install/lib/libQt6Core.so.6"
collect_application_runtime "$work/install/bin/PowerComm104" "$work/collected" "$TEST_QT/lib"
cmp "$TEST_QT/lib/libQt6Core.so.6" "$work/collected/libQt6Core.so.6"
TEST_QT_LIBRARY="$TEST_QT/lib/libQt6Core.so.6" collect_application_runtime "$work/install/bin/PowerComm104" "$work/other" "$TEST_QT/lib"
printf 'different Qt library' > "$work/install/lib/libQt6Core.so.6"
if collect_application_runtime "$work/install/bin/PowerComm104" "$work/other" "$TEST_QT/lib"; then exit 1; fi
rm "$TEST_QT/lib/libQt6Core.so.6"
if collect_application_runtime "$work/install/bin/PowerComm104" "$work/other" "$TEST_QT/lib"; then exit 1; fi
unset TEST_QT_LIBRARY
bash "$root/packaging/checklinuxqt.sh"
if TEST_MISSING=1 bash "$root/packaging/checklinuxqt.sh"; then exit 1; fi
for app in PowerComm104 PowerComm61850 PowerCommModbus PowerComm103; do
    bash "$root/packaging/packagerunlinux.sh" "$work/install" "$work/out" "$app" 1.2.3
    output="$(bash "$work/out/${app}_1.2.3.run" argument)"
    [ "$output" = "$app:argument" ]
done
if bash "$root/packaging/packagerunlinux.sh" "$work/install" "$work/out" Unsupported 1.2.3; then exit 1; fi
if bash "$root/packaging/packagerunlinux.sh" "$work/install" "$work/out" PowerComm104 invalid; then exit 1; fi
if TEST_MISSING=1 bash "$root/packaging/packagerunlinux.sh" "$work/install" "$work/out" PowerComm104 1.2.3; then exit 1; fi
[ "$(bash "$work/out/PowerComm104_1.2.3.run" argument)" = 'PowerComm104:argument' ]

# Launch the workbench from the archive and use only its extracted siblings.
mkdir -p "$work/install/libexec/libredwg" "$work/suite"
for tool in bin/PowerCommFiles bin/PowerCommNetwork libexec/libredwg/dwg2dxf; do
    cp "$work/install/bin/PowerComm104" "$work/install/$tool"
done
cat > "$work/install/bin/PowerCommTools" <<'SUITE'
#!/usr/bin/env bash
set -eu
test -f powercomm-detached.pids
for child in PowerComm104 PowerComm61850 PowerCommModbus PowerComm103 PowerCommFiles PowerCommNetwork; do
    test "$(./"$child" "$1")" = "$child:$1"
done
test "$(../libexec/libredwg/dwg2dxf "$1")" = "dwg2dxf:$1"
echo "PowerCommTools:$1"
SUITE
chmod +x "$work/install/bin/PowerCommTools"
package_suite() {
    bash "$root/packaging/packagerunlinux.sh" "$work/install" "$work/suite" PowerCommTools 1.2.3
}
for tool in bin/PowerComm103 bin/PowerCommNetwork libexec/libredwg/dwg2dxf; do
    chmod -x "$work/install/$tool"
    if package_suite; then exit 1; fi
    chmod +x "$work/install/$tool"
done
if TEST_MISSING_FOR=PowerCommFiles package_suite; then exit 1; fi
test ! -e "$work/suite/PowerCommTools_1.2.3.run"
package_suite
packages=("$work/suite/"*.run)
test "${#packages[@]}" -eq 1
test "${packages[0]}" = "$work/suite/PowerCommTools_1.2.3.run"
output="$("${packages[0]}" 'suite argument')"
test "$output" = 'PowerCommTools:suite argument'

# Model the detached executable with a short-lived binary from the same extraction.
cat > "$work/install/bin/PowerComm104" <<'WINDOW'
#!/usr/bin/env bash
set -eu
test -f powercomm-detached.pids
cp /bin/sleep child
mv child PowerComm104
./PowerComm104 1 </dev/null >/dev/null 2>&1 &
pid=$!
for ((i=0; i<100; ++i)); do
    [ "/proc/$pid/exe" -ef ./PowerComm104 ] && break
    sleep 0.005
done
test "/proc/$pid/exe" -ef ./PowerComm104
printf '%s\n' "$pid" >> powercomm-detached.pids
printf '%s\n' "$pid" "$PWD" > "$1"
WINDOW
bash "$root/packaging/packagerunlinux.sh" "$work/install" "$work/out" PowerComm104 1.2.4
bash "$work/out/PowerComm104_1.2.4.run" "$work/window"
mapfile -t window < "$work/window"
test ! -e "/proc/${window[0]}/exe"
test ! -d "${window[1]}"
echo 'Linux .run packaging tests passed'

# The workbench starts children beside its own executable. Verify the suite
# AppImage staging includes them, while standalones keep only their own binary.
image_input="$work/PowerCommTools_1.2.3_linux_x64"
mkdir -p "$image_input"/{bin,lib,plugins,Qml} "$work/images"
for app in PowerCommTools PowerComm104 PowerComm61850 PowerCommModbus PowerCommFiles PowerCommNetwork PowerComm103; do
    printf '#!/bin/sh\nexit 0\n' > "$image_input/bin/$app"
    chmod +x "$image_input/bin/$app"
done
cat > "$work/tools/appimagetool" <<'IMAGE'
#!/usr/bin/env bash
set -euo pipefail
find "$1/usr/bin" -mindepth 1 -maxdepth 1 -type f -printf '%f\n' | LC_ALL=C sort > "$2"
IMAGE
chmod +x "$work/tools/appimagetool"
bash "$root/packaging/appimage_linux.sh" "$image_input" "$work/images"
cmp -s "$work/images/PowerCommTools-1.2.3-x86_64.AppImage" <(printf '%s\n' \
    PowerComm103 PowerComm104 PowerComm61850 PowerCommFiles PowerCommModbus PowerCommNetwork PowerCommTools)
[ "$(cat "$work/images/PowerCommModbus-1.2.3-x86_64.AppImage")" = PowerCommModbus ]
[ "$(cat "$work/images/PowerComm103-1.2.3-x86_64.AppImage")" = PowerComm103 ]
rm "$image_input/bin/PowerComm103"
bash "$root/packaging/appimage_linux.sh" "$image_input" "$work/images-legacy"
cmp -s "$work/images-legacy/PowerCommTools-1.2.3-x86_64.AppImage" <(printf '%s\n' \
    PowerComm104 PowerComm61850 PowerCommFiles PowerCommModbus PowerCommNetwork PowerCommTools)
rm "$image_input/bin/PowerCommModbus"
if bash "$root/packaging/appimage_linux.sh" "$image_input" "$work/missing-images"; then exit 1; fi
if bash "$root/packaging/package_linux.sh" "$image_input" "$work/missing-suite"; then exit 1; fi
echo 'Linux suite staging tests passed'
