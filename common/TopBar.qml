import QtQuick
import Qt5Compat.GraphicalEffects

import ValleyPlayer

// 封面页
Rectangle {
    id: topBar
    anchors.fill: parent
    color: "transparent"
    radius: 10

    // 播放列表打开时原地虚化
    property bool blurred: false

    Image {
        id: bg1
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        clip: true
        // 有嵌入封面用封面，否则默认背景图
        source: Player.coverSource !== "" ? Player.coverSource : "qrc:/img/img/bg-3.jpg"
        visible: true
    }

    Rectangle {
        id: mask
        anchors.fill: parent
        color: "black"
        radius: 10
        clip: true
        visible: false
    }

    OpacityMask {
        anchors.fill: mask
        source: bg1
        maskSource: mask
    }

    FastBlur {
        id: blur
        anchors.fill: parent
        source: bg1
        radius: topBar.blurred ? 32 : 0
        // 不虚化时隐藏，避免盖掉上面 OpacityMask 的圆角
        visible: radius > 0
        Behavior on radius {
            NumberAnimation {
                duration: 200
            }
        }
    }
}
