import QtQuick
import ValleyPlayer

/*
 * 轻量错误提示：只在 QMediaPlayer 报错时出现，4 秒后自动消失。
 * 不占常驻布局，也不改变主界面外观。
 */
Rectangle {
    id: root

    property string message: ""

    width: Math.min(parent ? parent.width - 40 : 300, textItem.implicitWidth + 28)
    height: 34
    radius: 6
    color: Theme.toastBackground
    opacity: 0
    visible: opacity > 0.01
    z: 100

    function show(text) {
        root.message = text
        root.opacity = 1
        hideTimer.restart()
    }

    function hide() {
        root.opacity = 0
    }

    Text {
        id: textItem
        anchors.centerIn: parent
        width: Math.min(root.width - 24, implicitWidth)
        text: root.message
        color: Theme.rowText
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        font.family: Theme.fontFamily
        font.pixelSize: 12
    }

    Behavior on opacity {
        NumberAnimation {
            duration: 180
        }
    }

    Timer {
        id: hideTimer
        interval: 4000
        onTriggered: root.hide()
    }
}