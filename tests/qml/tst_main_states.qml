import QtQuick
import QtTest
import ValleyPlayer

/*
 * M3 双态：mini 480 → Ctrl+L 760 → Esc 480；TitleBar 列表键 checked 跟随；
 * expanded 时 PlaylistPanel/SearchField 可见。Settings 可能恢复上次 expanded，
 * init 里先强制收起，保证每条用例从 mini 开始。
 */
TestCase {
    id: testCase
    name: "MainStates"
    when: windowShown
    visible: true
    width: 640
    height: 900

    Component {
        id: mainComponent
        Main {}
    }

    property var mainWindow: null

    function init() {
        mainWindow = createTemporaryObject(mainComponent, testCase)
        verify(mainWindow !== null)
        mainWindow.expanded = false
        mainWindow.requestActivate()
        wait(300)
        waitForRendering(mainWindow.contentItem)
    }

    function cleanup() {
        mainWindow = null
    }

    function test_initialMiniHeight() {
        compare(mainWindow.height, 480)
        verify(!mainWindow.expanded)
        const listButton = findChild(mainWindow, "listButton")
        verify(listButton !== null)
        compare(listButton.checked, false)
        compare(listButton.hovered, false)
    }

    function test_ctrlLTogglesExpandedAndBack() {
        keyClick(Qt.Key_L, Qt.ControlModifier)
        tryCompare(mainWindow, "expanded", true, 1500)
        tryCompare(mainWindow, "height", 760, 1500)

        const listButton = findChild(mainWindow, "listButton")
        verify(listButton !== null)
        tryCompare(listButton, "checked", true)

        const panel = findChild(mainWindow, "playlistPanel")
        const searchField = findChild(mainWindow, "searchField")
        verify(panel !== null && searchField !== null)
        tryCompare(panel, "visible", true)

        keyClick(Qt.Key_Escape)
        tryCompare(mainWindow, "expanded", false, 1500)
        tryCompare(mainWindow, "height", 480, 1500)
        tryCompare(listButton, "checked", false)
    }

    function test_listButtonClickKeepsBinding() {
        const listButton = findChild(mainWindow, "listButton")
        verify(listButton !== null)
        mouseClick(listButton)
        tryCompare(mainWindow, "expanded", true, 1500)
        tryCompare(listButton, "checked", true)
        mouseClick(listButton)
        tryCompare(mainWindow, "expanded", false, 1500)
        tryCompare(listButton, "checked", false)
    }

    function test_listButtonMatchesExpanded() {
        const listButton = findChild(mainWindow, "listButton")
        verify(listButton !== null)
        mainWindow.expanded = true
        tryCompare(listButton, "checked", true, 1000)
        mainWindow.expanded = false
        tryCompare(listButton, "checked", false, 1000)
    }
}
