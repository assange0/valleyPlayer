import QtQuick
import QtQuick.Controls

/*
 * VolumeControl —— 音量图标 + 延迟弹出滑条。
 *
 * 交互意图用两个 Timer 统一管理（替代旧版多重 hovered/focusing 判断）：
 *   图标 hover 150ms 才打开 Popup，避免鼠标划过时闪一下；
 *   离开图标/弹层后 200ms 才关闭，鼠标从图标移进 Popup 时不会误关。
 * 全部状态通过 volume/muted 属性注入，点击只发 muteToggled，
 * 拖动只发 volumeChanged，由 Main 写回 PlayerController。
 */
Item {
    id: root

    objectName: "volumeControl"
    implicitWidth: 28
    implicitHeight: 28
    width: implicitWidth
    height: implicitHeight

    property real volume: 0.7
    property bool muted: false

    // QML 会为 property volume 自动生成 volumeChanged 变化信号，不能再声明
    // 同名带参 signal（会报 Duplicate signal name）。因此用户拖动滑条通过
    // volumeChangeRequested(real) 发出意图，Main 写回 PlayerController.volume。
    signal volumeChangeRequested(real value)
    signal muteToggled()

    readonly property real effectiveVolume: root.muted ? 0 : root.volume
    readonly property url volumeIcon: {
        if (root.effectiveVolume <= 0.001)
            return "qrc:/qt/qml/ValleyPlayer/icons/volume-mute.svg"
        if (root.effectiveVolume < 0.5)
            return "qrc:/qt/qml/ValleyPlayer/icons/volume-low.svg"
        return "qrc:/qt/qml/ValleyPlayer/icons/volume-high.svg"
    }
    readonly property bool hovered: controlHover.hovered

    HoverHandler {
        id: controlHover
    }

    onHoveredChanged: {
        if (hovered) {
            closeTimer.stop()
            openTimer.restart()
        } else {
            openTimer.stop()
            closeTimer.restart()
        }
    }

    Timer {
        id: openTimer
        interval: 150
        onTriggered: if (root.hovered) popup.open()
    }

    Timer {
        id: closeTimer
        interval: 200
        onTriggered: if (!root.hovered && !popupHover.hovered) popup.close()
    }

    IconButton {
        id: volumeButton
        objectName: "volumeButton"
        anchors.centerIn: parent
        iconSize: 20
        iconSource: root.volumeIcon
        tooltip: root.muted ? qsTr("取消静音") : qsTr("静音")
        onClicked: root.muteToggled()
    }

    Popup {
        id: popup
        objectName: "volumePopup"
        parent: root
        x: (root.width - width) / 2
        y: -height - Theme.spacingXs
        width: 144
        height: 48
        padding: Theme.spacingMd
        modal: false
        focus: false
        closePolicy: Popup.NoAutoClose

        background: Rectangle {
            radius: Theme.radiusCard
            color: Theme.surface
            border.width: 1
            border.color: Theme.pressed
        }

        contentItem: Item {
            implicitWidth: 120
            implicitHeight: 24

            HoverHandler {
                id: popupHover
                onHoveredChanged: {
                    if (popupHover.hovered) {
                        closeTimer.stop()
                    } else if (!root.hovered) {
                        closeTimer.restart()
                    }
                }
            }

            Slider {
                id: volumeSlider
                objectName: "volumeSlider"
                anchors.fill: parent
                from: 0
                to: 1
                value: root.volume
                hoverEnabled: true
                onMoved: root.volumeChangeRequested(value)

                background: Rectangle {
                    x: volumeSlider.leftPadding
                    y: volumeSlider.topPadding + volumeSlider.availableHeight / 2 - height / 2
                    width: volumeSlider.availableWidth
                    height: 4
                    radius: 2
                    color: Theme.pressed

                    Rectangle {
                        width: volumeSlider.visualPosition * parent.width
                        height: parent.height
                        radius: parent.radius
                        color: Theme.accent
                    }
                }

                handle: Rectangle {
                    x: volumeSlider.leftPadding + volumeSlider.visualPosition
                        * (volumeSlider.availableWidth - width)
                    y: volumeSlider.topPadding + volumeSlider.availableHeight / 2 - height / 2
                    width: 12
                    height: 12
                    radius: 6
                    color: Theme.accent
                }
            }
        }
    }
}