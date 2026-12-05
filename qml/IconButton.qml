import QtQuick
import QtQuick.Controls

/*
 * IconButton —— 所有图标按钮的唯一实现（对应 REWRITE_PLAN §4.3）。
 *
 * 为什么不用 Controls 的 Button 再改 background：这里只需要“图标 + 四种状态”，
 * 自绘 Item 更轻，也便于 hover/pressed/focus/checked 全部映射到 Theme token；
 * 旧代码里十份重复的 MouseArea 正是要消灭的东西。
 *
 * 约定：
 *  - 调用方给 objectName（QML 测试用 findChild 定位，如 closeButton）；
 *  - 所有按钮必须传 tooltip（用 attached ToolTip，hover 后才出现）；
 *  - checkable/checked 用于循环模式等开关型按钮，accentActive 控制激活态是否用品牌色。
 */
Item {
    id: root

    property url iconSource
    property string tooltip: ""
    property bool checkable: false
    property bool checked: false
    // 默认点击自动翻转 checked；当调用方把 checked 绑定到外部状态时（如
    // TitleBar 的展开键），必须设 autoToggle: false，否则 JS 赋值会打断绑定。
    property bool autoToggle: true
    property bool accentActive: false
    property int iconSize: 20

    signal clicked()

    implicitWidth: 28
    implicitHeight: 28
    width: implicitWidth
    height: implicitHeight
    activeFocusOnTab: true
    opacity: enabled ? 1.0 : 0.4

    // 暴露给 QML 测试/调用方的只读状态，避免测试直接摸内部 MouseArea。
    readonly property bool hovered: mouseArea.containsMouse
    readonly property bool pressed: mouseArea.pressed
    readonly property string tooltipText: ToolTip.text
    readonly property bool tooltipVisible: ToolTip.visible

    // ToolTip 用 attached property：每个 IconButton 自动拥有独立提示，
    // 不需要手工管理 Popup 的父子关系；hover 才 visible。
    ToolTip.text: root.tooltip
    ToolTip.delay: 500
    ToolTip.timeout: 3000
    ToolTip.visible: root.hovered && root.tooltip.length > 0

    function activate() {
        if (!root.enabled)
            return
        if (root.checkable && root.autoToggle)
            root.checked = !root.checked
        root.clicked()
    }

    // 键盘可访问：Tab 聚焦后 Space/Enter 等价于点击。
    Keys.onSpacePressed: root.activate()
    Keys.onReturnPressed: root.activate()
    Keys.onEnterPressed: root.activate()

    // 背景态：checked 优先，然后是 pressed → hover → 透明。
    // 颜色全部来自 Theme，不在组件里写魔法色值。
    Rectangle {
        id: background
        objectName: "background"
        anchors.fill: parent
        radius: Theme.radiusButton
        color: {
            if (root.checked)
                return root.accentActive ? Theme.accent : Theme.pressed
            // 非开关型按钮也可用 accentActive 表示“正在生效”（如播放中）。
            if (!root.checkable && root.accentActive)
                return Theme.accent
            if (root.pressed)
                return Theme.pressed
            if (root.hovered)
                return Theme.hover
            return "transparent"
        }

        // 所有 IconButton 的 hover/pressed/checked 过渡统一 120ms，避免列表行
        // 120ms、按钮瞬切造成同一屏两套节奏。
        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }

    // 键盘 focus ring：只在 activeFocus 时出现，不占布局空间。
    Rectangle {
        id: focusRing
        objectName: "focusRing"
        anchors.fill: parent
        radius: Theme.radiusButton
        color: "transparent"
        border.width: 2
        border.color: Theme.accent
        visible: root.activeFocus
    }

    Image {
        id: icon
        objectName: "icon"
        anchors.centerIn: parent
        width: Math.min(root.iconSize, root.width)
        height: width
        source: root.iconSource
        sourceSize.width: root.iconSize
        sourceSize.height: root.iconSize
        fillMode: Image.PreserveAspectFit
        smooth: true
    }

    MouseArea {
        id: mouseArea
        objectName: "mouseArea"
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        acceptedButtons: Qt.LeftButton
        onPressed: root.forceActiveFocus()
        onClicked: root.activate()
    }
}