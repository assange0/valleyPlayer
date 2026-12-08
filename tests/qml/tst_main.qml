import QtQuick
import QtTest
import ValleyPlayer

TestCase {
    name: "MainSmoke"
    when: windowShown

    function test_playbackModeEnumIsVisibleToQml() {
        compare(Player.RepeatOnce, 1)
        compare(Player.Sequential, 2)
        compare(Player.LoopAll, 3)
        compare(Player.Shuffle, 4)
        compare(PlaylistModel.Missing, 1)
    }

    function test_closeHidesWhenTrayIsAvailable() {
        let component = Qt.createComponent("qrc:/qt/qml/ValleyPlayer/Main.qml")
        verify(component.status === Component.Ready, component.errorString())
        let window = component.createObject(null, { trayEnabled: false, visible: true })
        verify(window !== null, component.errorString())
        window.trayAvailable = true
        window.close()
        compare(window.visible, false)
        window.destroy()
    }

    function test_windowLoads() {
        let component = Qt.createComponent("qrc:/qt/qml/ValleyPlayer/Main.qml")
        verify(component.status === Component.Ready, component.errorString())
        let window = component.createObject(null, { trayEnabled: false })
        verify(window !== null, component.errorString())
        compare(window.width, 450)
        compare(window.height, 500)
        compare(window.playlistOpen, false)
        window.playlistOpen = true
        compare(window.playlistOpen, true)
        window.close()
        window.destroy()
    }
}
