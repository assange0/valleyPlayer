import QtQuick
import QtQuick.Effects
import ValleyPlayer

/*
 * 封面页。
 * 播放列表打开时用 MultiEffect 做一次真正的模糊；关闭时只显示原图。
 * 封面来自 Player.coverSource（image provider），不再走 data-URI。
 */
Rectangle {
    id: topBar

    property bool blurred: false

    anchors.fill: parent
    color: "transparent"

    Image {
        id: coverImage
        anchors.fill: parent
        fillMode: Image.PreserveAspectCrop
        clip: true
        asynchronous: true
        cache: false
        source: Player.coverSource.length > 0 ? Player.coverSource : "qrc:/img/img/bg-3.jpg"
        sourceSize.width: width
        sourceSize.height: height
    }

    MultiEffect {
        anchors.fill: parent
        source: coverImage
        visible: topBar.blurred
        blurEnabled: true
        blur: 0.8
        blurMax: 32
        autoPaddingEnabled: false
    }
}