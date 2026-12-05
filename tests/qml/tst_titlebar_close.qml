import QtQuick
import QtTest
import ValleyPlayer

/*
 * M2 关闭语义：TitleBar 不再自己 Qt.quit()，只发 closeRequested；
 * Main 根据 SystemTrayIcon.available 决定 hide 还是 quit。
 * 这个测试如果退出 runner，就说明关闭逻辑仍被写死在 TitleBar 里。
 */
TestCase {
    id: testCase
    name: "TitleBarClose"
    when: windowShown
    visible: true
    width: 640
    height: 480

    Component {
        id: titleBarComponent
        TitleBar {
            x: 100
            y: 100
            width: 440
            height: 32
        }
    }

    property var bar: null

    SignalSpy {
        id: closeSpy
        signalName: "closeRequested"
    }

    function init() {
        bar = createTemporaryObject(titleBarComponent, testCase)
        verify(bar !== null)
        closeSpy.target = bar
        closeSpy.clear()
        waitForRendering(testCase)
    }

    function cleanup() {
        bar = null
    }

    function test_closeButtonEmitsSignalOnly() {
        const closeButton = findChild(bar, "closeButton")
        verify(closeButton !== null)
        mouseClick(closeButton)
        tryCompare(closeSpy, "count", 1)
        // 能执行到这一行说明 Qt.quit() 没有被 TitleBar 调用。
        verify(true)
    }
}