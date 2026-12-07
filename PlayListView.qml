import QtQuick
import QtQuick.Controls

import ValleyPlayer

// 播放列表
Rectangle {
    // 不用 anchors.fill：push 后几何归 StackView 管，锚定几何会报 conflicting anchors；
    // 常驻时 parent=topArea、push 后 parent=StackView contentItem，两者同尺寸
    width: parent ? parent.width : 0
    height: parent ? parent.height : 0
    // 深色半透明遮罩：把任意亮度的虚化封面压到中暗，保证浅字可读；随列表淡入淡出
    color: "#80000000"
    radius: 10

    // 歌曲列表
    ListView {
        id: playlistView
        anchors.fill: parent
        focus: true
        // 不裁剪的话，滚动时行会画出视图边界、盖到标题栏上
        clip: true
        model: Player.playlist
        currentIndex: Player.currentIndex
        highlightFollowsCurrentItem: false
        highlight: Rectangle {
            width: playlistView.width
            height: 30
            color: "#33ffffff"
            radius: 5
            y: playlistView.currentItem ? playlistView.currentItem.y : 0
            Behavior on y {
                SpringAnimation {
                    spring: 3
                    damping: 0.2
                }
            }
        }
        delegate: ItemDelegate {
            id: row
            width: playlistView.width
            height: 30
            hoverEnabled: true
            // 不用样式自带的背景（按下/获得焦点时整行会变成浅色），保持透明
            background: Rectangle {
                color: "transparent"
            }

            Text {
                font.pixelSize: 14
                color: "#eeeeee"
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: 15
                font.family: {
                    "Droid Sans"
                    "Noto Sans CJK SC"
                    "微软雅黑"
                }
                text: model.title
            }

            // 悬停时显示的移除按钮，点击只移除这一首
            Image {
                id: removeBtn
                anchors.right: parent.right
                anchors.rightMargin: 12
                anchors.verticalCenter: parent.verticalCenter
                width: 18
                height: 18
                source: "qrc:/img/img/close.png"
                visible: row.hovered

                MouseArea {
                    anchors.fill: parent
                    onClicked: Player.removeAt(index)
                }
            }

            onClicked: Player.playAt(index)
        }

        ScrollIndicator.vertical: ScrollIndicator {
        }
    }
}
