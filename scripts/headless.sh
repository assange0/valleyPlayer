#!/usr/bin/env bash
# 所有自动化测试的入口：显式 offscreen，避免继承宿主机 WAYLAND_DISPLAY。
# 用法：scripts/headless.sh <command> [args...]
set -euo pipefail

unset WAYLAND_DISPLAY
unset DISPLAY

export QT_QPA_PLATFORM=offscreen

exec "$@"