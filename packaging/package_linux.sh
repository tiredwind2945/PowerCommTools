#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(dirname "$script_dir")"
install_dir="${1:-$repo_root/install/linux-release}"
output_dir="${2:-$repo_root/dist}"
application="$install_dir/bin/PowerCommTools"

if [ ! -x "$application" ]; then
    echo "未找到已安装的 Release 程序：$application" >&2
    echo "请先在目标 Linux 发行版构建并执行 cmake --install。" >&2
    exit 1
fi

mkdir -p "$output_dir"
echo "Linux 发布格式和目标发行版尚未确定。"
echo "应用已就绪：$application"
echo "确定 AppImage/目录包策略后，在本脚本中加入 Qt 6 QML 依赖收集。"
