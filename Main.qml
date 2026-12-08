pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import Qt.labs.platform

import ValleyPlayer
import "./common" as Common

ApplicationWindow {
    id: mainWindow

    visible: true
    flags: Qt.FramelessWindowHint | Qt.Window
    width: 450
    height: 500
    minimumWidth: 450
    maximumWidth: 450
    minimumHeight: 500
    maximumHeight: 500
    title: qsTr("Valley Player")
    color: "transparent"

    // 播放列表的显示状态；不再用 StackView 做两态切换。
    property bool playlistOpen: false
    property bool forceQuit: false
    property bool trayEnabled: true
    property bool trayAvailable: false
    readonly property bool canHideToTray: trayAvailable

    function openPlaylist() {
        playlistOpen = true
    }

    function togglePlaylist() {
        playlistOpen = !playlistOpen
    }

    function toggleWindow() {
        if (mainWindow.visible && mainWindow.visibility !== Window.Minimized) {
            mainWindow.hide()
        } else {
            mainWindow.showNormal()
            mainWindow.raise()
            mainWindow.requestActivate()
        }
    }

    onPlaylistOpenChanged: {
        if (playlistOpen)
            Qt.callLater(playlistView.ensureCurrentVisible)
    }

    // 有可用托盘时关闭 = 隐藏；没有托盘时按正常关闭退出。
    onClosing: function(close) {
        if (canHideToTray && !forceQuit) {
            close.accepted = false
            mainWindow.hide()
        }
    }

    Common.TitleBar {
        id: titleBar
        anchors.top: parent.top
        anchors.left: parent.left
        width: parent.width
        height: Theme.titleBarHeight
        showPlaylistActions: mainWindow.playlistOpen
        onClearPlaylistRequested: clearDialog.open()
        onMinimizeRequested: mainWindow.showMinimized()
        onCloseRequested: mainWindow.close()
    }

    Item {
        id: content
        anchors.top: titleBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        Rectangle {
            anchors.fill: parent
            color: "transparent"

            Rectangle {
                id: topArea
                anchors.top: parent.top
                anchors.left: parent.left
                width: parent.width
                height: Theme.coverHeight

                Common.TopBar {
                    id: cover
                    blurred: mainWindow.playlistOpen
                }

                Item {
                    id: playlistLayer
                    anchors.fill: parent
                    opacity: mainWindow.playlistOpen ? 1 : 0
                    visible: opacity > 0.01
                    enabled: mainWindow.playlistOpen

                    Behavior on opacity {
                        NumberAnimation {
                            duration: 200
                        }
                    }

                    PlayListView {
                        id: playlistView
                        anchors.fill: parent
                    }
                }
            }

            Common.ControlBar {
                id: controlBar
                onOpenPlaylistRequested: mainWindow.openPlaylist()
                onTogglePlaylistRequested: mainWindow.togglePlaylist()
            }

            Toast {
                id: errorToast
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: controlBar.top
                anchors.bottomMargin: 8
            }
        }

    }

    ConfirmDialog {
        id: clearDialog
        title: qsTr("清空播放列表")
        message: qsTr("确定要清空整个播放列表吗？此操作不可撤销。")
        onAccepted: Player.clearPlaylist()
    }

    Connections {
        target: Player
        function onLastErrorChanged() {
            if (Player.lastError.length > 0)
                errorToast.show(Player.lastError)
        }
    }

    Shortcut {
        sequence: "Space"
        onActivated: Player.togglePlay()
    }

    Shortcut {
        sequence: "Esc"
        onActivated: {
            if (mainWindow.playlistOpen)
                mainWindow.playlistOpen = false
            else if (mainWindow.canHideToTray)
                mainWindow.hide()
        }
    }

    Shortcut {
        sequence: "Ctrl+Q"
        onActivated: {
            mainWindow.forceQuit = true
            Qt.quit()
        }
    }

    Loader {
        id: trayLoader
        active: mainWindow.trayEnabled

        sourceComponent: SystemTrayIcon {
            id: trayIcon
            visible: true
            icon.source: "qrc:/img/img/Play.svg"
            Component.onCompleted: mainWindow.trayAvailable = available
            onActivated: mainWindow.toggleWindow()

            menu: Menu {
                MenuItem {
                    text: (mainWindow.visible && mainWindow.visibility !== Window.Minimized) ? qsTr("隐藏窗口") : qsTr("显示窗口")
                    onTriggered: mainWindow.toggleWindow()
                }

                MenuSeparator {
                }

                MenuItem {
                    text: Player.playing ? qsTr("暂停") : qsTr("播放")
                    onTriggered: Player.togglePlay()
                }

                MenuItem {
                    text: qsTr("上一首")
                    enabled: Player.playlist.count > 0
                    onTriggered: Player.previous()
                }

                MenuItem {
                    text: qsTr("下一首")
                    enabled: Player.playlist.count > 0
                    onTriggered: Player.next()
                }

                MenuSeparator {
                }

                MenuItem {
                    text: qsTr("退出")
                    onTriggered: {
                        mainWindow.forceQuit = true
                        Qt.quit()
                    }
                }
            }
        }
    }
}