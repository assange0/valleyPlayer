import QtQuick
import QtTest
import ValleyPlayer

/*
 * M1 VolumeControl：点击图标发 muteToggled；hover 150ms 打开 Popup，
 * 离开 200ms 关闭。测试不依赖 PlayerController。
 */
TestCase {
    id: testCase
    name: "VolumeControl"
    when: windowShown
    visible: true
    width: 640
    height: 480

    Component {
        id: volumeComponent
        VolumeControl {
            x: 250
            y: 200
            volume: 0.7
            muted: false
        }
    }

    property var control: null

    SignalSpy {
        id: muteSpy
        signalName: "muteToggled"
    }

    SignalSpy {
        id: volumeSpy
        signalName: "volumeChangeRequested"
    }

    function init() {
        control = createTemporaryObject(volumeComponent, testCase)
        verify(control !== null)
        muteSpy.target = control
        muteSpy.clear()
        volumeSpy.target = control
        volumeSpy.clear()
        waitForRendering(testCase)
    }

    function cleanup() {
        control = null
    }

    function test_muteClick() {
        const button = findChild(control, "volumeButton")
        verify(button !== null)
        mouseClick(button)
        tryCompare(muteSpy, "count", 1)
    }

    function test_popupIntentDelay() {
        const button = findChild(control, "volumeButton")
        const popup = findChild(control, "volumePopup")
        verify(button !== null)
        verify(popup !== null)
        verify(!popup.opened)

        mouseMove(button, 14, 14)
        // 150ms 意图延迟后才打开。
        tryCompare(popup, "opened", true, 1500)

        // 移出图标/弹层，200ms 后关闭。
        mouseMove(testCase, 10, 10)
        tryCompare(popup, "opened", false, 2000)
    }

    function test_popupSliderEmitsVolume() {
        const button = findChild(control, "volumeButton")
        const popup = findChild(control, "volumePopup")
        verify(button !== null)
        verify(popup !== null)

        mouseMove(button, 14, 14)
        tryCompare(popup, "opened", true, 1500)

        const slider = findChild(control, "volumeSlider")
        verify(slider !== null)
        mousePress(slider, 24, slider.height / 2)
        mouseMove(slider, 100, slider.height / 2)
        mouseRelease(slider, 100, slider.height / 2)

        // 点击轨道 + 拖动各触发一次 moved()，至少一次即可。
        tryVerify(function() { return volumeSpy.count >= 1 }, 2000)
    }
}