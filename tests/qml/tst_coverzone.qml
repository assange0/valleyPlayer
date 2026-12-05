import QtQuick
import QtTest
import ValleyPlayer

/*
 * M2 CoverZone：属性注入 empty/loading/coverSource，验证：
 *  - scrim 存在且渐变 alpha = Theme 0.55 → 0.25；
 *  - empty 时 EmptyState/引导按钮可见；
 *  - loading 指示显隐；
 *  - 非空时封面卡可见。
 */
TestCase {
    id: testCase
    name: "CoverZone"
    when: windowShown
    visible: true
    width: 640
    height: 480

    Component {
        id: coverComponent
        CoverZone {
            x: 100
            y: 100
            width: 400
            height: 250
            coverSource: "qrc:/qt/qml/ValleyPlayer/icons/app.svg"
            empty: false
            loading: false
        }
    }

    property var zone: null

    function init() {
        zone = createTemporaryObject(coverComponent, testCase)
        verify(zone !== null)
        waitForRendering(testCase)
    }

    function cleanup() {
        zone = null
    }

    function test_scrimGradient() {
        const scrim = findChild(zone, "scrim")
        verify(scrim !== null)
        verify(scrim.gradient !== null)
        compare(scrim.gradient.stops.length, 2)
        verify(Math.abs(scrim.gradient.stops[0].color.a - 0.55) < 0.02)
        verify(Math.abs(scrim.gradient.stops[1].color.a - 0.25) < 0.02)
        compare(scrim.gradient.stops[0].position, 0)
        compare(scrim.gradient.stops[1].position, 1)
    }

    function test_emptyState() {
        zone.empty = true
        const emptyState = findChild(zone, "emptyState")
        const card = findChild(zone, "coverCard")
        verify(emptyState !== null)
        verify(card !== null)
        tryCompare(emptyState, "visible", true)
        const emptyText = findChild(zone, "emptyStateText")
        verify(emptyText !== null)
        compare(emptyText.text, qsTr("拖入音频文件，或点击添加"))
        verify(findChild(zone, "emptyAddButton") !== null)
        verify(!card.visible)
    }

    function test_loadingIndicator() {
        zone.empty = false
        zone.loading = true
        const indicator = findChild(zone, "loadingIndicator")
        verify(indicator !== null)
        tryCompare(indicator, "visible", true)

        zone.loading = false
        tryCompare(indicator, "visible", false)
    }

    function test_coverCardVisibleWhenNotEmpty() {
        zone.empty = false
        zone.loading = false
        const card = findChild(zone, "coverCard")
        verify(card !== null)
        tryCompare(card, "visible", true)
    }
}