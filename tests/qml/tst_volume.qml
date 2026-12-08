import QtQuick
import QtTest
import ValleyPlayer

TestCase {
    id: testCase
    name: "VolumeControlSmoke"
    when: windowShown
    width: 240
    height: 240

    Component {
        id: volumeWindow
        Window {
            width: 240
            height: 240
            visible: true
            property alias control: control
            VolumeControl {
                id: control
                anchors.centerIn: parent
            }
        }
    }

    function test_popupOpensOnHoverAndClosesOnLeave() {
        let window = volumeWindow.createObject(null)
        verify(window !== null)
        let control = window.control
        compare(control.popupOpen, false)

        mouseMove(control, 16, 16)
        tryCompare(control, "popupOpen", true, 1000)

        mouseMove(window.contentItem, 5, 5)
        tryCompare(control, "popupOpen", false, 1500)
        window.close()
        window.destroy()
    }
}
