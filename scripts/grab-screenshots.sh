#!/usr/bin/env bash
# 生成 L4 视觉验收截图：build/screenshots/{mini,expanded,empty,error}.png。
# 只使用 offscreen，不开真实窗口。
#
# 为什么分两遍：mini 需要 MultiEffect 模糊，必须 OpenGL；但 Qt 6.12 的
# OpenGL/offscreen 窗口在同一进程 480→760 resize 后 grabWindow 会拿到黑帧。
# expanded.png 因此用第二个进程，并在 QML 组件创建前通过 initialProperties
# 设为 expanded=true / ready=false，窗口以 760 直接出现，避免 show 后再 resize。
set -euo pipefail

cd "$(dirname "$0")/.."

cmake --build build --target grab_screenshots

QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=opengl ./build/grab_screenshots
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=opengl ./build/grab_screenshots --expanded-only

echo "screenshots:"
ls -1 "$(pwd)/build/screenshots"/*.png
