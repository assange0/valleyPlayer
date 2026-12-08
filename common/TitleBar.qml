import QtQuick
import QtQuick.Window
import QtQuick.Controls
import ValleyPlayer

/*
 * 无边框标题栏：拖拽区 + 播放列表操作 + 最小化/关闭。
 * 不再直接访问 mainWindow；所有窗口操作通过信号交给 Main。
 */
Rectangle {
    id: titleBar

    signal clearPlaylistRequested
    signal minimizeRequested
    signal closeRequested
    signal toggleMaximizeRequested

    property bool showPlaylistActions: false
    property bool maximized: false
    property Window window: null

    readonly property bool dragging: dragHandler.active

    color: Theme.titleBar
    topLeftRadius: maximized ? 0 : Theme.radius
    topRightRadius: maximized ? 0 : Theme.radius

    DragHandler {
        id: dragHandler
        target: null
        onActiveChanged: {
            if (active && titleBar.window)
                titleBar.window.startSystemMove()
        }
    }

    TapHandler {
        acceptedButtons: Qt.LeftButton
        onDoubleTapped: titleBar.toggleMaximizeRequested()
    }

    Label {
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: qsTr("Valley Player")
        color: Theme.titleText
        font.family: Theme.fontFamily
        font.pointSize: Theme.fontTitleBarPoint
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 5
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4

        IconButton {
            buttonSize: Theme.titleButtonSize
            iconSize: Theme.titleButtonSize
            iconSource: "qrc:/img/img/Trash.svg"
            tooltip: qsTr("清空播放列表")
            visible: titleBar.showPlaylistActions
            onClicked: titleBar.clearPlaylistRequested()
        }

        IconButton {
            buttonSize: Theme.titleButtonSize
            iconSize: Theme.titleButtonSize
            iconSource: "qrc:/img/img/Minimize.svg"
            tooltip: qsTr("最小化")
            onClicked: titleBar.minimizeRequested()
        }

        IconButton {
            buttonSize: Theme.titleButtonSize
            iconSize: Theme.titleButtonSize
            iconSource: "qrc:/img/img/Close.svg"
            tooltip: qsTr("关闭")
            onClicked: titleBar.closeRequested()
        }
    }
}