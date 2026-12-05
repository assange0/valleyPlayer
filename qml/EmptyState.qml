import QtQuick

/*
 * EmptyState —— 空歌单引导（M2）。
 *
 * 只负责展示和发出 addRequested；真正的 FileDialog 在 Main，M3 再在 CoverZone
 * 外层加 DropArea。文字用 darkInk，因为 CoverZone 空态背景是深色 panel，
 * 保证与 M0 的浅色下区形成清晰层级。
 */
Item {
    id: root

    objectName: "emptyState"
    signal addRequested()

    Column {
        anchors.centerIn: parent
        width: Math.max(0, Math.min(280, root.width - Theme.spacingXl * 2))
        spacing: Theme.spacingLg

        Text {
            objectName: "emptyStateText"
            width: parent.width
            text: qsTr("拖入音频文件，或点击添加")
            color: Theme.darkInk
            font.pixelSize: Theme.fontBody
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        // 大号添加键：白色圆底保证深色 SVG 图标在深色空态背景上可见。
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 72
            height: 72
            radius: 36
            color: Theme.surface

            IconButton {
                objectName: "emptyAddButton"
                anchors.centerIn: parent
                width: 56
                height: 56
                iconSize: 28
                iconSource: "qrc:/qt/qml/ValleyPlayer/icons/folder-add.svg"
                tooltip: qsTr("添加文件")
                onClicked: root.addRequested()
            }
        }
    }
}