pragma Singleton

import QtQuick

/*
 * Theme —— 唯一的设计 token 来源（对应 REWRITE_PLAN §4.2）。
 *
 * 为什么用 pragma Singleton：QML 里所有组件都通过 `Theme.accent` / `Theme.spacingMd`
 * 取同一个值，改主题只改这一处。注意 Qt 6.12 生成 qmldir 时还需要 CMake 里的
 * 源文件属性 QT_QML_SINGLETON_TYPE（见 CMakeLists.txt）；只写 pragma 不会让
 * qmldir 出现 `singleton Theme ...`，运行时 Theme.xxx 会是 undefined。
 *
 * 颜色统一写成 Qt.rgba，透明度一眼可见；hover/pressed 的黑白百分比是叠加在
 * 背景上的“薄膜”，不是不透明色，所以必须保留 alpha。
 */
QtObject {
    // ---- 品牌色：全应用唯一的强调色 ----
    readonly property color accent: "#E0705F"

    // ---- 下区（mini/expanded 的浅色面板）----
    readonly property color panel: "#F7F7F8"
    readonly property color surface: "#FFFFFF"

    // 下区文字：主文字 / 次级文字
    readonly property color ink: "#1F2328"
    readonly property color ink2: "#6B7280"

    // ---- 上区（封面/模糊图上）的文字 ----
    readonly property color darkInk: "#FFFFFF"
    readonly property color darkInk2: "#D9D9D9"

    // ---- scrim：封面图上的黑色渐变遮罩，保证白字可读 ----
    // 顶部 55% 黑 → 底部 25% 黑（旧版最大的可读性硬伤修复点）。
    readonly property color scrimTop: Qt.rgba(0, 0, 0, 0.55)
    readonly property color scrimBottom: Qt.rgba(0, 0, 0, 0.25)
    readonly property real scrimTopOpacity: 0.55
    readonly property real scrimBottomOpacity: 0.25

    // ---- 交互态薄膜（下区浅底）----
    readonly property color hover: Qt.rgba(0, 0, 0, 0.06)
    readonly property color pressed: Qt.rgba(0, 0, 0, 0.10)

    // ---- 交互态薄膜（上区深底）----
    readonly property color hoverOnDark: Qt.rgba(1, 1, 1, 0.10)
    readonly property color pressedOnDark: Qt.rgba(1, 1, 1, 0.16)

    // ---- 圆角节奏 ----
    readonly property int radiusWindow: 12
    readonly property int radiusCard: 10
    readonly property int radiusButton: 8
    readonly property int radiusRow: 6

    // ---- 间距节奏：4 / 8 / 12 / 16 / 24 ----
    readonly property int spacingXs: 4
    readonly property int spacingSm: 8
    readonly property int spacingMd: 12
    readonly property int spacingLg: 16
    readonly property int spacingXl: 24

    // ---- 字号节奏：18 / 14 / 12 / 11 ----
    readonly property int fontTitle: 18
    readonly property int fontBody: 14
    readonly property int fontCaption: 12
    readonly property int fontMicro: 11

    // Qt 6 的 font.weight 接受 1..1000 的数值（600 = DemiBold）。
    readonly property int fontWeightSemibold: 600
}