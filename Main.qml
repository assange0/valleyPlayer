import QtQuick
import QtQuick.Controls
import Qt.labs.platform

import ValleyPlayer
import "./common" as Common

ApplicationWindow {
    id: mainWindow
    visible: true
    flags: Qt.FramelessWindowHint | Qt.Window
    width: 440
    height: 490
    title: qsTr("Valley Player")
    color: "transparent"

    // 打开播放列表
    function openPlaylist() {
        if (stackView.depth === 1)
            stackView.push(playlistView)
    }

    // 打开/关闭播放列表
    function togglePlaylist() {
        if (stackView.depth > 1)
            stackView.pop()
        else
            stackView.push(playlistView)
    }

    Common.TitleBar {
        id: titleBar
        anchors.top: parent.top
        anchors.left: parent.left
        width: parent.width
        height: 30
        showPlaylistActions: stackView.depth > 1
    }

    // 标题栏以下的原有内容，整体下移 30px
    Item {
        id: content
        anchors.top: titleBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        Rectangle {
            id: secBg
            anchors.fill: parent
            color: "transparent"
            radius: 10
            Rectangle {
                id: topArea
                anchors.top: parent.top
                anchors.left: parent.left
                width: parent.width
                height: 240
                radius: 10

                // 封面：始终在最底层，播放列表打开时原地虚化
                Common.TopBar {
                    id: cover
                    blurred: stackView.depth > 1
                }

                // 只负责播放列表的显示/隐藏，淡入淡出，封面保持不动
                StackView {
                    id: stackView
                    anchors.fill: parent
                    // StackView 不允许 pop 掉最后一个 item，所以留一个空底页：
                    // depth 1 = 列表关闭，depth 2 = 列表打开
                    initialItem: Item {}

                    pushEnter: Transition {
                        OpacityAnimator {
                            from: 0
                            to: 1
                            duration: 200
                        }
                    }
                    popExit: Transition {
                        OpacityAnimator {
                            from: 1
                            to: 0
                            duration: 200
                        }
                    }
                }

                // 常驻实例（不是 Component）：pop 后不会被销毁，滚动位置保留
                PlayListView {
                    id: playlistView
                    visible: false
                }
            }
        }

        Common.ControlBar {
            id: controlBar
        }
    }

    // 托盘设置
    SystemTrayIcon {
        id: trayAera
        visible: true
        icon.source: "qrc:/img/img/play.png"
        onActivated: {
            mainWindow.show()
            mainWindow.raise()
            mainWindow.requestActivate()
        }

        menu: Menu {
            MenuItem {
                text: qsTr("Quit")
                onTriggered: Qt.quit()
            }
        }
    }
}
