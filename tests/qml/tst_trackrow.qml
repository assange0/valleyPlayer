import QtQuick
import QtTest
import QtQuick.Controls as Controls
import ValleyPlayer

/*
 * M3 TrackRow：required property 注入、双击发 playRequested(0)、
 * hover 才出现 removeButton 且点击发 removeRequested(0)。
 */
TestCase {
    id: testCase
    name: "TrackRow"
    when: windowShown
    visible: true
    width: 640
    height: 480

    Component {
        id: rowComponent
        TrackRow {
            x: 40
            y: 40
            width: 400
            index: 0
            url: "file:///tmp/trackrow-test.mp3"
            title: "测试曲目"
            artist: "测试歌手"
            duration: 125000
        }
    }

    property var row: null

    SignalSpy {
        id: playSpy
        signalName: "playRequested"
    }

    SignalSpy {
        id: removeSpy
        signalName: "removeRequested"
    }

    function init() {
        row = createTemporaryObject(rowComponent, testCase)
        verify(row !== null)
        playSpy.target = row
        removeSpy.target = row
        playSpy.clear()
        removeSpy.clear()
        waitForRendering(testCase)
    }

    function cleanup() {
        row = null
    }

    function test_doubleClickPlays() {
        mouseDoubleClickSequence(row, row.width / 2, row.height / 2)
        tryCompare(playSpy, "count", 1)
        compare(playSpy.signalArguments[0][0], 0)
    }

    function test_contextMenuHasThreeItems() {
        const menu = findChild(row, "trackMenu")
        verify(menu !== null)
        compare(menu.contentData.length, 3)

        const favoriteItem = findChild(row, "favoriteMenuItem")
        verify(favoriteItem !== null)
        compare(favoriteItem.text, qsTr("收藏"))

        row.favorite = true
        compare(favoriteItem.text, qsTr("取消收藏"))
    }

    function test_hoverShowsRemoveAndClickRemoves() {
        const removeButton = findChild(row, "removeButton")
        verify(removeButton !== null)
        verify(!removeButton.visible)

        mouseMove(row, row.width / 2, row.height / 2)
        tryCompare(removeButton, "visible", true)
        mouseClick(removeButton)
        tryCompare(removeSpy, "count", 1)
        compare(removeSpy.signalArguments[0][0], 0)
    }
}
