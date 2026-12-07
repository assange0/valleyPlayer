import QtQuick
import Qt5Compat.GraphicalEffects

import ValleyPlayer

// 封面页
Rectangle {
    id: topBar
    anchors.fill: parent
    color: "transparent"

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
        visible: topBar.blurred
        Behavior on visible {
            NumberAnimation {
                duration: 200
            }
        }
    }
}
