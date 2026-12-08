import QtQuick
import QtQuick.Controls
import ValleyPlayer

Dialog {
    id: root

    property string message: ""

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 320
    modal: true
    title: qsTr("请确认")
    standardButtons: Dialog.Ok | Dialog.Cancel

    contentItem: Text {
        text: root.message
        wrapMode: Text.WordWrap
        color: Theme.ink
        font.family: Theme.fontFamily
        font.pointSize: Theme.fontSubtitlePoint
        padding: 12
    }

    background: Rectangle {
        color: Theme.panel
        radius: Theme.radius
        border.width: 1
        border.color: Theme.hover
    }
}