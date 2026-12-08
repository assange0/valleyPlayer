pragma Singleton

import QtQuick

/*
 * 唯一的视觉 token 来源。
 * 颜色/尺寸沿用当前 2017 版界面，只把散落的魔法数字集中起来。
 */
QtObject {
    // 字体：按平台选一个真实存在的 family，不再写无效的“回退列表”。
    readonly property string fontFamily: Qt.platform.os === "windows"
                                         ? "Microsoft YaHei"
                                         : "Noto Sans CJK SC"

    // 面板与文字
    readonly property color panel: "#f5f5f5"
    readonly property color titleBar: "#202020"
    readonly property color titleText: "#dddddd"
    readonly property color ink: "#000000"
    readonly property color ink2: "#888888"
    readonly property color timeText: "#aaaaaa"
    readonly property color accent: "#ee938b"
    readonly property color hover: "#dfdfdf"
    readonly property color pressed: "#cccccc"
    readonly property color rowText: "#eeeeee"
    readonly property color rowMuted: "#99eeeeee"
    readonly property color overlay: "#80000000"
    readonly property color danger: "#ffb4a8"
    readonly property color toastBackground: "#dd202020"

    // 尺寸
    readonly property int titleBarHeight: 30
    readonly property int coverHeight: 240
    readonly property int controlBarHeight: 230
    readonly property int infoHeight: 109
    readonly property int sideWidth: 140
    readonly property int buttonSize: 32
    readonly property int titleButtonSize: 24
    readonly property int rowHeight: 30
    readonly property int radius: 10
    readonly property int radiusButton: 4

    // 字号（pointSize 与当前代码一致）
    readonly property int fontTitlePoint: 24
    readonly property int fontSubtitlePoint: 10
    readonly property int fontTimePoint: 9
    readonly property int fontTitleBarPoint: 10
    readonly property int fontRowPixel: 14
}