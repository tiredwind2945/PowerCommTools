#!/usr/bin/env bash
set -euo pipefail

# Keep dependency resolution immutable until this pin is deliberately updated.
readonly framework_pin=1780931d35632984724f7d1414f414085e73b85d
: "${CI_PROJECT_DIR:?}" "${CI_PIPELINE_ID:?}" "${CI_SERVER_URL:?}" "${QT_ROOT:?}"
[[ $CI_PIPELINE_ID =~ ^[0-9]+$ ]] || { echo 'Invalid CI_PIPELINE_ID' >&2; exit 1; }

cd -- "$CI_PROJECT_DIR"
work="$(mktemp -d "${TMPDIR:-/tmp}/powercommtools-ci.XXXXXXXX")"
trap 'rm -rf -- "$work"' EXIT
framework="$work/framework"
build="$work/build"
prefix="$work/install"
staged_package="$work/package"
artifacts="$CI_PROJECT_DIR/package/$CI_PIPELINE_ID"
[[ ! -L "$CI_PROJECT_DIR/package" && ! -L "$artifacts" ]] || {
    echo 'Refusing to write artifacts through a symbolic link' >&2; exit 1;
}
mkdir -p -- "$staged_package" "$artifacts"
# Retried jobs use the same pipeline ID. Remove only their own known outputs,
# so a failed retry never re-exports an older package or manifest.
rm -f -- "$artifacts"/PowerComm104_*.run "$artifacts"/PowerComm61850_*.run "$artifacts"/PowerCommModbus_*.run \
    "$artifacts/build-metadata.json"

bash tests/packaging/linuxruntest.sh
python3 tests/packaging/linuxqmltest.py
export PATH="$QT_ROOT/bin:$PATH" CMAKE_PREFIX_PATH="$QT_ROOT" LD_LIBRARY_PATH="$QT_ROOT/lib"
bash packaging/checklinuxqt.sh

# Supply credentials only to the fetch subprocess; never modify the runner's Git config.
askpass="$work/git-askpass"
cat > "$askpass" <<'ASKPASS'
#!/bin/sh
case "$1" in
    *Username*) printf '%s\n' "${GITLAB_DEPENDENCY_USER:-}" ;;
    *Password*) printf '%s\n' "${GITLAB_DEPENDENCY_PASSWORD:-}" ;;
    *) exit 1 ;;
esac
ASKPASS
chmod 700 "$askpass"
git init -q "$framework"
git -C "$framework" remote add origin "${CI_SERVER_URL%/}/jwang3/powercommframework.git"
fetch_framework() {
    GIT_ASKPASS="$askpass" GIT_TERMINAL_PROMPT=0 \
        git -C "$framework" -c credential.helper= fetch "$@"
}
if ! fetch_framework --depth=1 origin "$framework_pin"; then
    # Some servers disallow downloading a SHA after it stops being the advertised tip.
    # Fetch its containing branch, but still check out and verify only the immutable pin.
    fetch_framework origin refs/heads/main
fi
git -C "$framework" checkout -q --detach "$framework_pin"
framework_sha="$(git -C "$framework" rev-parse HEAD)"
[[ $framework_sha == "$framework_pin" ]]
tools_sha="$(git rev-parse HEAD)"

cmake -S . -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_STANDARD=17 \
    -DCMAKE_CXX_STANDARD_REQUIRED=ON \
    -DPOWERCOMMTOOLS_BUILD_SUITE=OFF \
    -DPOWERCOMMTOOLS_BUILD_IEC103_APP=OFF \
    -DPOWERCOMMTOOLS_BUILD_IEC104_APP=ON \
    -DPOWERCOMMTOOLS_BUILD_IEC61850_APP=ON \
    -DPOWERCOMMTOOLS_BUILD_MODBUS_APP=ON \
    -DCMAKE_INSTALL_PREFIX="$prefix" \
    -DPOWERCOMM_FRAMEWORK_SOURCE_DIR="$framework"
cmake --build "$build" --target powercomm104 powercomm61850 powercommmodbus --parallel "$(nproc)"
cmake --install "$build" --prefix "$prefix"

version="$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$build/CMakeCache.txt")"
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || {
    echo 'Expected a three-component product version in CMakeCache.txt' >&2; exit 1;
}
for app in PowerComm104 PowerComm61850 PowerCommModbus; do
    bash packaging/packagerunlinux.sh "$prefix" "$staged_package" "$app" "$version"
    release="$staged_package/${app}_${version}.run"
    test -s "$release"
    bash packaging/linuxsmoketest.sh "$release" "$app"
done

printf '{\n  "version": "%s",\n  "toolsCommit": "%s",\n  "frameworkCommit": "%s"\n}\n' \
    "$version" "$tools_sha" "$framework_sha" > "$staged_package/build-metadata.json"
install -m 0755 -- "$staged_package/"*.run "$artifacts/"
install -m 0644 -- "$staged_package/build-metadata.json" "$artifacts/"
