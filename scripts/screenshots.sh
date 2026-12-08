#!/usr/bin/env bash
# 生成 README 截图：用 Xvfb + xcb 让 shader 效果（MultiEffect）真正渲染。
# 不用宿主机 Wayland，也不依赖系统托盘。
set -euo pipefail
cd "$(dirname "$0")/.."

for display in 99 100 101; do
    if ! xdpyinfo -display ":$display" >/dev/null 2>&1; then
        Xvfb ":$display" -screen 0 800x600x24 >/tmp/valleyplayer-xvfb.log 2>&1 &
        xvfb_pid=$!
        trap 'kill "$xvfb_pid" 2>/dev/null || true' EXIT
        sleep 1
        DISPLAY=":$display" env -u WAYLAND_DISPLAY QT_QPA_PLATFORM=xcb \
            ./build/dev/screenshot_tool docs "$@"
        exit 0
    fi
done

echo "No free Xvfb display (99-101)" >&2
exit 1
