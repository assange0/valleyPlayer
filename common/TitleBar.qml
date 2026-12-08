import QtQuick
import QtQuick.Controls

import ValleyPlayer

// 无边框窗口标题栏：拖拽区 + 播放列表操作 + 最小化/关闭
Rectangle {
    id: titleBar

    // 由 Main.qml 传入：只有在播放列表页才显示"移除/清空"
    property bool showPlaylistActions: false

    color: "#202020"
    topLeftRadius: 10
    topRightRadius: 10

    // 拖拽窗口：交给系统窗口管理器（X11 / Wayland 都适用）
    DragHandler {
        target: null
        onActiveChanged: if (active) mainWindow.startSystemMove()
    }

    Label {
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: qsTr("Valley Player")
        color: "#dddddd"
        font.pointSize: 10
    }

    // 标题栏按钮（Qt6 内联组件，避免 4 份重复代码）
    component IconButton: Rectangle {
        id: button
        property string iconSource: ""
        signal triggered

        width: 24
        height: 24
        radius: 3
        color: "transparent"

        Image {
            anchors.fill: parent
            source: button.iconSource
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onEntered: button.color = "#40ffffff"
            onExited: button.color = "transparent"
            onClicked: button.triggered()
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 5
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4

        IconButton {
            iconSource: "qrc:/img/img/Trash.svg"
            visible: titleBar.showPlaylistActions
            onTriggered: Player.clearPlaylist()
        }

        IconButton {
            iconSource: "qrc:/img/img/Minimize.svg"
            onTriggered: mainWindow.showMinimized()
        }

        IconButton {
            iconSource: "qrc:/img/img/Close.svg"
            onTriggered: mainWindow.close()
        }
    }
}
