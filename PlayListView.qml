pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import ValleyPlayer

// 播放列表：常驻实例，只由 Main 的播放列表层控制显隐/透明度。
Rectangle {
    id: root

    anchors.fill: parent
    color: Theme.overlay

    function ensureCurrentVisible() {
        if (Player.playlist.count > 0 && Player.currentIndex >= 0)
            listView.positionViewAtIndex(Player.currentIndex, ListView.Contain)
    }

    ListView {
        id: listView
        anchors.fill: parent
        model: Player.playlist
        currentIndex: Player.currentIndex
        clip: true
        focus: false
        highlightFollowsCurrentItem: false

        highlight: Rectangle {
            width: listView.width
            height: Theme.rowHeight
            color: "#33ffffff"
            radius: 5
            visible: listView.currentItem !== null
            y: listView.currentItem ? listView.currentItem.y : 0

            Behavior on y {
                SpringAnimation {
                    spring: 3
                    damping: 0.2
                }
            }
        }

        delegate: PlaylistRow {
        }

        ScrollIndicator.vertical: ScrollIndicator {
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 6
        visible: Player.playlist.count === 0

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("播放列表为空")
            color: Theme.rowText
            font.family: Theme.fontFamily
            font.pixelSize: 15
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("点击 + 添加音乐")
            color: Theme.rowMuted
            font.family: Theme.fontFamily
            font.pixelSize: 12
        }
    }

    Connections {
        target: Player
        function onCurrentIndexChanged() {
            Qt.callLater(root.ensureCurrentVisible)
        }
    }

    Component.onCompleted: ensureCurrentVisible()
}