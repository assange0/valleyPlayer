import QtQuick

/*
 * Toast —— 底部独立浮层（错误/提示），3 秒自动消失。
 *
 * 旧版把错误塞进歌手文本（errorString || author）；这里独立成组件，
 * Main 只监听 PlayerController.errorChanged 调 show()。用 opacity 动画
 * 而不是 visible 布尔，避免消失时生硬闪断。
 */
Rectangle {
    id: root

    objectName: "toast"
    property string message: ""

    width: Math.min(400, messageText.implicitWidth + Theme.spacingXl * 2)
    height: 36
    radius: Theme.radiusButton
    color: Qt.rgba(Theme.ink.r, Theme.ink.g, Theme.ink.b, 0.94)
    opacity: 0
    visible: opacity > 0
    z: 100

    function show(text) {
        if (!text || text.length === 0)
            return
        message = text
        opacity = 1
        hideTimer.restart()
    }

    Behavior on opacity {
        NumberAnimation {
            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    Timer {
        id: hideTimer
        interval: 3000
        onTriggered: root.opacity = 0
    }

    Text {
        id: messageText
        objectName: "toastText"
        anchors.centerIn: parent
        width: Math.min(implicitWidth, root.width - Theme.spacingXl * 2)
        text: root.message
        color: Theme.darkInk
        font.pixelSize: Theme.fontCaption
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
    }
}