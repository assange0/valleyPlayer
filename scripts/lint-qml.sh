#!/usr/bin/env bash
# 对源 QML 跑 Qt 6 qmllint；必须能找到构建树里的 ValleyPlayer 模块。
set -euo pipefail

build_dir="${1:-build/dev}"
qmllint_bin="${QMLLINT:-qmllint6}"

if ! command -v "$qmllint_bin" >/dev/null 2>&1; then
    echo "qmllint6 not found; set QMLLINT to the Qt 6 qmllint binary" >&2
    exit 1
fi

cd "$(dirname "$0")/.."

"$qmllint_bin" -I "$build_dir" --max-warnings 0 \
    Main.qml \
    PlayListView.qml \
    PlaylistRow.qml \
    ConfirmDialog.qml \
    Toast.qml \
    common/*.qml
