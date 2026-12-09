import QtQuick
import QtQuick.Controls
import QtQuick.Effects
import ValleyPlayer

/* 进度条：沿用旧版细条 + 圆形 handle，修复绑定和切歌后的位置显示。 */
Slider {
    id: timeSlider

    from: 0
    to: Player.duration > 0 ? Player.duration : 1
    value: 0
    anchors.left: parent.left
    anchors.top: parent.top
    implicitWidth: parent.width
    implicitHeight: 12

    Binding {
        target: timeSlider
        property: "value"
        value: Player.position
        when: !timeSlider.pressed
    }

    background: Rectangle {
        id: barBg
        x: 0
        y: 0
        width: parent.width
        height: parent.height
        gradient: Gradient {
            GradientStop {
                position: 0.00
                color: "#e3e5e2"
            }
            GradientStop {
                position: 0.50
                color: "#efe0e3"
            }
            GradientStop {
                position: 1.00
                color: "#e3e5e2"
            }
        }
        border.width: 1
        border.color: "#e0d6de"

        Rectangle {
            id: readyBg
            anchors.top: parent.top
            anchors.left: parent.left
            width: timeHandle.x + timeHandle.implicitWidth / 2
            height: parent.height
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop {
                    position: 0
                    color: "#ebc6d2"
                }
                GradientStop {
                    position: 1
                    color: "#8594a8"
                }
            }
        }
    }

    handle: Rectangle {
        id: timeHandle
        x: timeSlider.visualPosition * (timeSlider.width - implicitWidth)
        y: (timeSlider.height - implicitHeight) / 2
        implicitWidth: 14
        implicitHeight: 14
        radius: 7
        color: timeSlider.pressed ? Theme.pressed : "#ffffff"
        border.width: 1
        border.color: "#d0bfcc"

        // 最初UI的时间进度条上的滑块手柄是有发光效果的，现在用Qt6的实现加回来
        RectangularShadow {
            anchors.fill: parent
            z: -1
            radius: parent.radius
            color: "#bbbbbb"
            blur: 5
            spread: 1
            offset: Qt.vector2d(0, 0)  // 居中外发光，不偏移
        }
    }

    onPressedChanged: {
        if (!pressed)
            Player.seek(value)
    }
}