import QtQuick
import QtQuick.Controls as Controls

/*
 * ConfirmDialog —— 清空歌单的二次确认（M3）。
 *
 * 用 Controls.Dialog 的 standardButtons（Yes/No）而不是自绘按钮：原生
 * 键盘焦点、Esc 取消、平台按钮顺序都由 Qt 处理。只有 Accepted（Yes）才发
 * cleared()，No/Esc 都只是关闭，调用方不会误清空。
 */
Controls.Dialog {
    id: root

    objectName: "confirmDialog"
    parent: Controls.Overlay.overlay
    anchors.centerIn: parent
    modal: true
    title: qsTr("清空播放列表")
    width: 320

    property int count: 0

    signal cleared()

    standardButtons: Controls.Dialog.Yes | Controls.Dialog.No
    onAccepted: root.cleared()

    contentItem: Text {
        objectName: "confirmText"
        text: qsTr("将删除 %1 首歌曲，此操作不可撤销。").arg(root.count)
        color: Theme.ink
        font.pixelSize: Theme.fontBody
        wrapMode: Text.WordWrap
        width: root.availableWidth
    }
}