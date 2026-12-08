#!/usr/bin/env bash
# 本地一键验证：配置 + 构建 + 测试 + QML lint。
set -euo pipefail
cd "$(dirname "$0")/.."

cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
./scripts/lint-qml.sh build/dev