#!/usr/bin/env bash
# 一键验证：配置 + 构建 + C++/QML 测试 + qmllint。
# 所有测试都在 offscreen 下跑，绝不开真实窗口。
set -euo pipefail

cd "$(dirname "$0")/.."

cmake -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure

# 注意：本机 /usr/bin/qmllint 是 Qt5 的旧工具，Qt6 版本是 qmllint6 /
# /usr/lib64/qt6/bin/qmllint；这里显式使用 Qt6 的绝对路径。
#
# 为什么脚本临时生成 qml/qmldir：qmllint 单文件模式靠“组件所在目录的 qmldir”
# 解析本模块类型；qt_add_qml_module 只把 qmldir 生成到 build/ValleyPlayer，
# 直接 lint 源码会误报 Theme 不是 singleton、所有 Theme.xxx 都 missing-property。
# 这里按 qml/*.qml 自动生成一份临时 qmldir（识别 pragma Singleton），
# 用 -i 显式导入，lint 完立即删除，不污染源码树。
lint_qmldir="qml/qmldir"
if [[ -e "$lint_qmldir" ]]; then
    echo "error: $lint_qmldir already exists; refusing to overwrite" >&2
    exit 1
fi
cleanup() {
    rm -f "$lint_qmldir"
}
trap cleanup EXIT

{
    echo "module ValleyPlayer"
    # 让 qmllint 同时拿到 C++ 类型（PlayerController/PlaylistModel/AppInfo）。
    # 只列 QML_FILES 的临时 qmldir 会让 Main.qml 里的 PlayerController 变成
    # unqualified；typeinfo 指向 build 树生成的 qmltypes 即可补齐。
    echo "typeinfo $(pwd)/build/ValleyPlayer/valleyPlayer_core.qmltypes"
    for qml_file in qml/*.qml; do
        qml_name="$(basename "$qml_file" .qml)"
        if grep -q '^pragma Singleton' "$qml_file"; then
            echo "singleton $qml_name 1.0 $(basename "$qml_file")"
        else
            echo "$qml_name 1.0 $(basename "$qml_file")"
        fi
    done
} > "$lint_qmldir"

/usr/lib64/qt6/bin/qmllint -I build -i "$lint_qmldir" --max-warnings 0 qml/*.qml
echo "qmllint: OK (0 warnings/errors)"
