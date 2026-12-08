import QtQuick
import ValleyPlayer

/*
 * 上一首 / 播放暂停 / 下一首。
 * 保持旧版中间圆形按钮的视觉，只是把重复的 MouseArea hover 逻辑收进 IconButton。
 */
Item {
    id: root
    implicitWidth: 170
    implicitHeight: Theme.infoHeight

    Item {
        id: previousArea
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        width: 50
        height: root.height

        IconButton {
            anchors.centerIn: parent
            buttonSize: 30
            iconSize: 30
            iconSource: "qrc:/img/img/Previous.svg"
            tooltip: qsTr("上一首")
            onClicked: Player.previous()
        }
    }

    Item {
        id: playArea
        anchors.left: previousArea.right
        anchors.right: nextArea.left
        anchors.verticalCenter: parent.verticalCenter
        height: root.height

        Rectangle {
            id: playBg1
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -3
            width: parent.width
            height: width
            radius: width / 2
            gradient: Gradient {
                GradientStop {
                    position: 0
                    color: "#dddddd"
                }
                GradientStop {
                    position: 0.7
                    color: Theme.panel
                }
            }
        }

        Rectangle {
            id: playBg2
            anchors.centerIn: parent
            anchors.verticalCenterOffset: 2
            width: parent.width - 10
            height: width
            radius: width / 2
            color: playButton.pressed ? Theme.pressed
                   : playButton.hovered ? Theme.hover
                   : Theme.panel
            border.width: 1
            border.color: Theme.hover

            IconButton {
                id: playButton
                anchors.centerIn: parent
                buttonSize: 60
                iconSize: 30
                showBackground: false
                iconSource: Player.playing ? "qrc:/img/img/Pause.svg"
                                           : "qrc:/img/img/Play.svg"
                tooltip: Player.playing ? qsTr("暂停") : qsTr("播放")
                onClicked: Player.togglePlay()
            }
        }
    }

    Item {
        id: nextArea
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: 50
        height: root.height

        IconButton {
            anchors.centerIn: parent
            buttonSize: 30
            iconSize: 30
            iconSource: "qrc:/img/img/Next.svg"
            tooltip: qsTr("下一首")
            onClicked: Player.next()
        }
    }
}