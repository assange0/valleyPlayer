import QtQuick
import QtQuick.Controls

/*
 * ProgressBar —— 可拖拽进度条（属性注入版）。
 *
 * 不 import/引用 PlayerController：position/duration/seekable 全部由 Main 注入，
 * 释放时只发 seekRequested(ms)。这样 L2 测试不需要真实媒体，也避免 QML 里
 * 出现播放状态判断。
 *
 * 旧版用 500ms Timer 轮询 position；Qt6 的 QMediaPlayer.position 有 notify，
 * 这里直接绑定，拖拽中只改 Slider 本地 value，释放才回写 seek。
 */
Item {
    id: root

    objectName: "progressBar"
    implicitHeight: 28

    property real position: 0
    property real duration: 0
    property bool seekable: false

    signal seekRequested(real ms)

    function formatTime(ms) {
        // 手动 mm:ss；不用 Qt.formatTime，避免它跟随 locale 输出不同格式。
        const totalSeconds = Math.max(0, Math.floor(ms / 1000))
        const minutes = Math.floor(totalSeconds / 60)
        const seconds = totalSeconds % 60
        return String(minutes).padStart(2, "0") + ":" + String(seconds).padStart(2, "0")
    }

    Slider {
        id: slider
        objectName: "progressSlider"
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: Theme.spacingLg
        anchors.rightMargin: Theme.spacingLg
        y: 0
        height: 16
        from: 0
        to: Math.max(1, root.duration)
        value: root.position
        hoverEnabled: true
        enabled: root.seekable && root.duration > 0

        onPressedChanged: {
            if (!pressed && root.seekable && root.duration > 0)
                root.seekRequested(value)
        }

        background: Rectangle {
            x: slider.leftPadding
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            width: slider.availableWidth
            height: slider.hovered || slider.pressed ? 8 : 4
            radius: height / 2
            color: Theme.pressed

            Rectangle {
                width: slider.visualPosition * parent.width
                height: parent.height
                radius: parent.radius
                color: Theme.accent
            }
        }

        handle: Rectangle {
            x: slider.leftPadding + slider.visualPosition * (slider.availableWidth - width)
            y: slider.topPadding + slider.availableHeight / 2 - height / 2
            width: 12
            height: 12
            radius: 6
            color: Theme.accent
            visible: slider.hovered || slider.pressed
        }
    }

    Text {
        id: leftTime
        objectName: "leftTime"
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: Theme.spacingLg
        text: root.formatTime(root.position)
        color: Theme.ink2
        font.pixelSize: Theme.fontMicro
    }

    Text {
        id: rightTime
        objectName: "rightTime"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: Theme.spacingLg
        text: root.formatTime(root.duration)
        color: Theme.ink2
        font.pixelSize: Theme.fontMicro
    }
}