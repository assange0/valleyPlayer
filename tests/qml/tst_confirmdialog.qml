import QtQuick
import QtTest
import QtQuick.Controls as Controls
import ValleyPlayer

/*
 * M3 ConfirmDialog：open 可见；No 不发 cleared；Yes 才发 cleared。
 */
TestCase {
    id: testCase
    name: "ConfirmDialog"
    when: windowShown
    visible: true
    width: 640
    height: 480

    Component {
        id: dialogComponent
        ConfirmDialog {
            count: 3
        }
    }

    property var dialog: null

    SignalSpy {
        id: clearedSpy
        signalName: "cleared"
    }

    function init() {
        dialog = createTemporaryObject(dialogComponent, testCase)
        verify(dialog !== null)
        clearedSpy.target = dialog
        clearedSpy.clear()
        dialog.open()
        tryCompare(dialog, "visible", true)
    }

    function cleanup() {
        if (dialog && dialog.visible)
            dialog.close()
        dialog = null
    }

    function test_noDoesNotClear() {
        const noButton = dialog.standardButton(Controls.Dialog.No)
        verify(noButton !== null)
        mouseClick(noButton)
        tryCompare(dialog, "visible", false)
        compare(clearedSpy.count, 0)
    }

    function test_yesClears() {
        const yesButton = dialog.standardButton(Controls.Dialog.Yes)
        verify(yesButton !== null)
        mouseClick(yesButton)
        tryCompare(clearedSpy, "count", 1)
    }
}
