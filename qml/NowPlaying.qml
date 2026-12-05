import QtQuick
import QtQuick.Layouts

/*
 * NowPlaying —— 当前曲目标题/艺术家 + 收藏键（mini 态 h56）。
 *
 * 只接收 title/artist/favorite/hasTrack 属性，不知道 PlayerController 的存在：
 * Main 负责绑定，L2 QML 测试可以注入任意状态，不需要真实播放。
 * 收藏键是 M4 的真功能：checkable + checked=favorite，点击只发 favoriteToggled，
 * 由 Main 调 PlayerController.toggleFavorite(currentUrl)。
 */
Item {
    id: root

    objectName: "nowPlaying"
    implicitHeight: 56

    property string title: ""
    property string artist: ""
    property bool favorite: false
    property bool hasTrack: false

    signal favoriteToggled()

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacingLg
        anchors.rightMargin: Theme.spacingSm
        anchors.topMargin: 6
        anchors.bottomMargin: 6
        spacing: Theme.spacingSm

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                id: titleText
                objectName: "nowPlayingTitle"
                Layout.fillWidth: true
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
                Layout.fillWidth: true
                text: root.artist
                color: Theme.ink2
                font.pixelSize: Theme.fontCaption
                elide: Text.ElideRight
                wrapMode: Text.NoWrap
                maximumLineCount: 1
            }
        }

        IconButton {
            objectName: "favoriteButton"
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 32
            Layout.preferredHeight: 32
            iconSize: 18
            checkable: true
            // checked 绑定 root.favorite，不能再用 IconButton 的自动翻转。
            autoToggle: false
            checked: root.favorite
            accentActive: root.favorite
            enabled: root.hasTrack
            iconSource: root.favorite
                ? "qrc:/qt/qml/ValleyPlayer/icons/heart-filled.svg"
                : "qrc:/qt/qml/ValleyPlayer/icons/heart.svg"
            tooltip: root.favorite ? qsTr("取消收藏") : qsTr("收藏")
            onClicked: root.favoriteToggled()
        }
    }
}
