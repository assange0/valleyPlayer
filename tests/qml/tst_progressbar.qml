import QtQuick
import QtTest
import ValleyPlayer

/*
 * M1 ProgressBar：属性注入驱动，不依赖 PlayerController/真实媒体。
 * 验证 value 跟随 position、时间标签格式、释放时发 seekRequested。
 */
TestCase {
    id: testCase
    name: "ProgressBar"
    when: windowShown
    visible: true
    width: 640
    height: 480

    Component {
        id: progressComponent
        ProgressBar {
            x: 100
            y: 100
            width: 400
            height: 28
            position: 0
            duration: 10000
            seekable: true
        }
    }

    property var bar: null

    SignalSpy {
        id: seekSpy
        signalName: "seekRequested"
    }

    function init() {
        bar = createTemporaryObject(progressComponent, testCase)
        verify(bar !== null)
        seekSpy.target = bar
        seekSpy.clear()
        waitForRendering(testCase)
    }

    function cleanup() {
        bar = null
    }

    function test_valueFollowsPositionAndTimeLabels() {
        const slider = findChild(bar, "progressSlider")
        verify(slider !== null)
        compare(slider.value, 0)
        compare(findChild(bar, "leftTime").text, "00:00")
        compare(findChild(bar, "rightTime").text, "00:10")

        bar.position = 2500
        tryCompare(slider, "value", 2500)
        compare(findChild(bar, "leftTime").text, "00:02")
    }

    function test_releaseEmitsSeekRequested() {
        const slider = findChild(bar, "progressSlider")
        verify(slider !== null)

        mousePress(slider, slider.width * 0.5, slider.height / 2)
        mouseRelease(slider, slider.width * 0.5, slider.height / 2)

        tryCompare(seekSpy, "count", 1)
        verify(seekSpy.signalArguments[0][0] > 0)
    }

    function test_disabledWhenNotSeekable() {
        bar.seekable = false
        const slider = findChild(bar, "progressSlider")
        verify(!slider.enabled)
    }
}