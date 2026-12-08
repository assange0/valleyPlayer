import QtQuick
import QtQuick.Controls
import ValleyPlayer

/*
 * 播放列表的一行。
 *
 * 可用性状态只影响这一行的显示：文件缺失/坏文件保留在列表里，用户仍可
 * 点击（会跳过）或手动删除；不会再静默消失。
 */
ItemDelegate {
    id: row

    required property int index
    required property string title
    required property int availability

    readonly property bool available: availability === PlaylistModel.Available
    readonly property bool missing: availability === PlaylistModel.Missing
    readonly property string statusText: missing ? qsTr("文件缺失") : qsTr("无法播放")

    width: ListView.view ? ListView.view.width : 0
    height: Theme.rowHeight
    hoverEnabled: true
    focus: false

    background: Rectangle {
        color: "transparent"
    }

    Accessible.role: Accessible.ListItem
    Accessible.name: row.title

    Text {
        id: titleText
        anchors.left: parent.left
        anchors.leftMargin: 15
        anchors.right: row.available ? removeButton.left : statusLabel.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        text: row.title
        elide: Text.ElideRight
        color: row.available ? Theme.rowText : Theme.rowMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontRowPixel
    }

    Text {
        id: statusLabel
        anchors.right: removeButton.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        visible: !row.available
        text: row.statusText
        color: Theme.danger
        font.family: Theme.fontFamily
        font.pixelSize: 11
    }

    IconButton {
        id: removeButton
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        buttonSize: 18
        iconSize: 18
        iconSource: "qrc:/img/img/Close.svg"
        tooltip: qsTr("从列表移除")
        visible: row.hovered || !row.available
        onClicked: Qt.callLater(function() { Player.removeAt(row.index) })
    }

    onClicked: Player.playAt(row.index)
}