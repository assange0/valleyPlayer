import QtQuick
import QtQuick.Controls
import ValleyPlayer

/*
 * 音量图标 + 悬停弹出的滑块。
 * 视觉保持旧版：120x40 的气泡和细滑块；交互上修复了“弹层不消失”和
 * “4x4 命中区抓不住”的问题。
 */
Item {
    id: root
    implicitWidth: Theme.buttonSize
    implicitHeight: Theme.buttonSize

    readonly property bool muted: Player.muted || Player.volume <= 0.001
    readonly property bool popupOpen: volumePopup.visible

    IconButton {
        id: volumeButton
        anchors.fill: parent
        tooltip: qsTr("音量 / 静音")
        iconSource: root.muted ? "qrc:/img/img/Volume-Mute.svg"
                   : Player.volume > 0.6 ? "qrc:/img/img/Volume-High.svg"
                   : "qrc:/img/img/Volume-Low.svg"
        onClicked: Player.toggleMute()
        onHoveredChanged: {
            if (hovered)
                volumePopup.open()
            else if (!popupHover.hovered && !volumeSlider.pressed)
                closeTimer.restart()
        }
    }

    Popup {
        id: volumePopup
        parent: root
        x: (root.width - width) / 2
        y: -height - 4
        width: 120
        height: 40
        padding: 0
        modal: false
        closePolicy: Popup.CloseOnEscape

        background: Image {
            anchors.fill: parent
            source: "qrc:/img/img/message.png"
            fillMode: Image.Stretch
        }

        contentItem: Item {
            anchors.fill: parent

            Slider {
                id: volumeSlider
                width: 100
                height: 20
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -5
                from: 0
                to: 1
                stepSize: 0.05
                value: 0
                onMoved: Player.volume = value

                Binding {
                    target: volumeSlider
                    property: "value"
                    value: Player.volume
                    when: !volumeSlider.pressed
                }

                background: Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: 4
                    radius: 2
                    color: Theme.panel

                    Rectangle {
                        height: parent.height
                        width: volumeSlider.visualPosition * parent.width
                        radius: height / 2
                        color: Theme.accent
                    }
                }

                handle: Rectangle {
                    x: volumeSlider.visualPosition * (volumeSlider.width - width)
                    y: (volumeSlider.height - height) / 2
                    width: 10
                    height: 10
                    radius: 5
                    color: Theme.accent
                }
            }

            HoverHandler {
                id: popupHover
                onHoveredChanged: {
                    if (hovered)
                        closeTimer.stop()
                    else if (!volumeButton.hovered && !volumeSlider.pressed)
                        closeTimer.restart()
                }
            }
        }

        onOpened: closeTimer.stop()
        onClosed: closeTimer.stop()
    }

    Timer {
        id: closeTimer
        interval: 180
        onTriggered: {
            if (!volumeButton.hovered && !popupHover.hovered && !volumeSlider.pressed)
                volumePopup.close()
        }
    }
}