import QtQuick
import QtQuick.Controls
import ValleyPlayer

/*
 * 通用图标按钮：统一 hover/pressed、点击光标、ToolTip 和可访问名称。
 * 长得和旧版 32x32 / 24x24 的按钮一致。
 */
Item {
    id: root

    property string iconSource: ""
    property string tooltip: ""
    property int buttonSize: 32
    property int iconSize: buttonSize
    property bool showBackground: true

    readonly property bool hovered: mouseArea.containsMouse
    readonly property bool pressed: mouseArea.pressed

    signal clicked

    implicitWidth: buttonSize
    implicitHeight: buttonSize

    Accessible.role: Accessible.Button
    Accessible.name: root.tooltip
    Accessible.onPressAction: root.clicked()

    Rectangle {
        id: background
        anchors.fill: parent
        radius: Theme.radiusButton
        color: !root.showBackground ? "transparent"
               : root.pressed ? Theme.pressed
               : root.hovered ? Theme.hover
               : "transparent"
        opacity: root.enabled ? 1.0 : 0.4
    }

    Image {
        anchors.centerIn: parent
        width: Math.min(root.iconSize, root.buttonSize)
        height: width
        source: root.iconSource
        sourceSize.width: Math.max(1, Math.round(width * 2))
        sourceSize.height: Math.max(1, Math.round(height * 2))
        fillMode: Image.PreserveAspectFit
        smooth: true
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }

    ToolTip.visible: root.hovered && root.tooltip.length > 0
    ToolTip.text: root.tooltip
    ToolTip.delay: 500
}