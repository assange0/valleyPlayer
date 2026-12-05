import QtQuick

/*
 * NowPlaying —— 当前曲目标题/艺术家（mini 与 expanded 共用）。
 *
 * 只接收 title/artist 属性，不知道 PlayerController 的存在：Main 负责绑定，
 * L2 QML 测试可以注入任意字符串，不需要真实播放。
 */
Item {
    id: root

    objectName: "nowPlaying"
    implicitHeight: 56

    property string title: ""
    property string artist: ""

    Column {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacingLg
        anchors.rightMargin: Theme.spacingLg
        anchors.topMargin: 6
        anchors.bottomMargin: 6
        spacing: 1

        Text {
            id: titleText
            objectName: "nowPlayingTitle"
            width: parent.width
            text: root.title.length > 0 ? root.title : qsTr("未选择曲目")
            color: Theme.ink
            font.pixelSize: Theme.fontTitle
            font.weight: Theme.fontWeightSemibold
            elide: Text.ElideRight
            wrapMode: Text.NoWrap
            maximumLineCount: 1
        }

        Text {
            id: artistText
            objectName: "nowPlayingArtist"
            width: parent.width
            text: root.artist
            color: Theme.ink2
            font.pixelSize: Theme.fontCaption
            elide: Text.ElideRight
            wrapMode: Text.NoWrap
            maximumLineCount: 1
        }
    }
}