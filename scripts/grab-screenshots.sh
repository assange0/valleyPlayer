#!/usr/bin/env bash
# 生成 L4 视觉验收截图：build/screenshots/{mini,empty,error}.png。
# 只使用 offscreen，不开真实窗口。
set -euo pipefail

cd "$(dirname "$0")/.."

cmake --build build --target grab_screenshots
QT_QPA_PLATFORM=offscreen ./build/grab_screenshots

echo "screenshots:"
ls -1 "$(pwd)/build/screenshots"/*.png
