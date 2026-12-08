#!/usr/bin/env bash
# 对源 QML 跑 Qt 6 qmllint；必须能找到构建树里的 ValleyPlayer 模块。
set -euo pipefail

build_dir="${1:-build/dev}"
qmllint_bin="${QMLLINT:-}"

if [[ -z "$qmllint_bin" ]]; then
    # openSUSE 同时提供 Qt5 的 qmllint；优先 Qt6 专用名字。
    for candidate in qmllint6 qmllint; do
        if command -v "$candidate" >/dev/null 2>&1; then
            qmllint_bin="$candidate"
            break
        fi
    done
fi

if [[ -z "$qmllint_bin" ]] || ! command -v "$qmllint_bin" >/dev/null 2>&1; then
    echo "Qt 6 qmllint not found; set QMLLINT to the binary" >&2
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
