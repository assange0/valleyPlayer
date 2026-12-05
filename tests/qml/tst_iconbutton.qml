import QtQuick
import QtTest
import ValleyPlayer

/*
 * M0 IconButton 验收：hover / pressed / checked 的背景态确实随 Theme token
 * 变化，tooltip 文本正确且 hover 后可见，键盘 focus ring 能出现。
 *
 * 断言颜色时逐通道比较，避免 QML color 的字符串格式（#AARRGGBB）差异。
 */
TestCase {
    id: testCase
    name: "IconButton"
    when: windowShown
    // qmltestrunner 用 QQuickView 承载测试；TestCase 默认 visible=false，
    // 不覆盖它的话测试 Item 不会被渲染，鼠标事件也不会命中。
    visible: true
    width: 640
    height: 480

    Component {
        id: buttonComponent
        IconButton {
            x: 200
            y: 100
            width: 32
            height: 32
            tooltip: "测试提示"
            iconSource: "qrc:/qt/qml/ValleyPlayer/icons/app.svg"
        }
    }

    property var button: null
    property var background: null

    function init() {
        button = createTemporaryObject(buttonComponent, testCase)
        verify(button !== null)
        background = findChild(button, "background")
        verify(background !== null)
        waitForRendering(testCase)
    }

    function cleanup() {
        button = null
        background = null
    }

    function sameColor(actual, expected) {
        return Math.abs(actual.r - expected.r) < 0.001
            && Math.abs(actual.g - expected.g) < 0.001
            && Math.abs(actual.b - expected.b) < 0.001
            && Math.abs(actual.a - expected.a) < 0.001
    }

    function test_default_is_transparent() {
        verify(sameColor(background.color, Qt.rgba(0, 0, 0, 0)))
        compare(button.checked, false)
        compare(button.hovered, false)
    }

    function test_hover_background() {
        mouseMove(button, 16, 16)
        tryCompare(button, "hovered", true)
        wait(160) // color Behavior 120ms
        verify(sameColor(background.color, Theme.hover))
    }

    function test_pressed_background() {
        mouseMove(button, 16, 16)
        mousePress(button, 16, 16)
        tryCompare(button, "pressed", true)
        wait(160) // color Behavior 120ms
        verify(sameColor(background.color, Theme.pressed))
        mouseRelease(button, 16, 16)
        tryCompare(button, "pressed", false)
    }

    function test_checked_accent_background() {
        button.checkable = true
        button.accentActive = true

        mouseClick(button, 16, 16)
        tryCompare(button, "checked", true)
        wait(160) // color Behavior 120ms
        verify(sameColor(background.color, Theme.accent))

        mouseClick(button, 16, 16)
        tryCompare(button, "checked", false)
        // 取消选中后回到 hover 态而不是 accent；mouseClick 不保证更新 hover，
        // 所以显式移入再断言。
        mouseMove(button, 16, 16)
        tryCompare(button, "hovered", true)
        wait(160) // color Behavior 120ms
        verify(sameColor(background.color, Theme.hover))
    }

    function test_tooltip() {
        compare(button.tooltipText, "测试提示")

        mouseMove(button, 16, 16)
        tryCompare(button, "hovered", true)
        // ToolTip.delay = 500ms，给足时间。
        tryCompare(button, "tooltipVisible", true, 2000)

        // 移出按钮后 tooltip 应消失。
        mouseMove(testCase, 10, 10)
        tryCompare(button, "hovered", false)
        tryCompare(button, "tooltipVisible", false, 2000)
    }

    function test_keyboard_focus_ring() {
        button.forceActiveFocus()
        tryCompare(button, "activeFocus", true)

        const ring = findChild(button, "focusRing")
        verify(ring !== null)
        compare(ring.visible, true)
    }
}