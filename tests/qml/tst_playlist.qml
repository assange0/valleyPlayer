import QtQuick
import QtTest
import ValleyPlayer

TestCase {
    id: testCase
    name: "PlaylistSmoke"
    when: windowShown

    function test_rowAvailabilityLabels() {
        let row = Qt.createQmlObject('import ValleyPlayer; import QtQuick; PlaylistRow { index: 0; title: "A"; availability: 1; width: 400; height: 30 }', testCase)
        verify(row !== null)
        compare(row.available, false)
        compare(row.missing, true)
        compare(row.statusText, "文件缺失")
        row.destroy()
    }
}
