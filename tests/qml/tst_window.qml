import QtQuick
import QtTest
import ValleyPlayer

/*
 * M0 窗口骨架的验收：窗口尺寸/可见/无边框，以及标题栏两个窗口按钮真的
 * 存在于对象树中。测试只读属性，不真的最小化/退出（Qt.quit() 会杀掉
 * qmltestrunner 自己）。
 */
TestCase {
    id: testCase
    name: "Window"
    when: windowShown
    visible: true
    width: 640
    height: 480

    Component {
        id: mainComponent
        Main {}
    }

    property var mainWindow: null

    function init() {
        mainWindow = createTemporaryObject(mainComponent, null)
        verify(mainWindow !== null)
        waitForRendering(mainWindow.contentItem)
    }

    function cleanup() {
        mainWindow = null
    }

    function test_window_geometry() {
        verify(mainWindow.visible)
        compare(mainWindow.width, 440)
        compare(mainWindow.height, 480)
        compare(mainWindow.title, qsTr("Valley Player"))
    }

    function test_window_is_frameless() {
        verify((mainWindow.flags & Qt.FramelessWindowHint) !== 0)
        // 透明窗口 + background 圆角：颜色必须是全透明，圆角才有意义。
        compare(mainWindow.color.a, 0)
    }

    function test_titlebar_buttons_exist() {
        const minButton = findChild(mainWindow, "minButton")
        const closeButton = findChild(mainWindow, "closeButton")

        verify(minButton !== null)
        verify(closeButton !== null)
        verify(minButton.visible)
        verify(closeButton.visible)
        verify(minButton.enabled)
        verify(closeButton.enabled)

        // 所有图标按钮都必须有 tooltip（Theme/IconButton 约定）。
        compare(minButton.tooltip, qsTr("最小化"))
        compare(closeButton.tooltip, qsTr("关闭"))
    }

    function test_titlebar_layout() {
        const titleBar = findChild(mainWindow, "titleBar")
        verify(titleBar !== null)
        compare(titleBar.height, 32)
    }
}