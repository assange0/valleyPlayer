import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Main —— 无边框 + 透明背景的迷你窗骨架（M0）。
 *
 * 窗口本身透明，真正的视觉底板是 background 里 radius = Theme.radiusWindow
 * 的 Rectangle：这样四个角能透出桌面，形成圆角窗。内容不画到角落，
 * 所以 M0 不需要额外的 mask。
 *
 * M0 只放标题栏 + 占位区，不实现 SwipeView / 播放逻辑：
 *  - M2 在 contentPlaceholder 处放 CoverZone（封面 + MultiEffect 模糊 + scrim）；
 *  - M1 在其下方接 NowPlaying + ProgressBar + TransportBar。
 */
ApplicationWindow {
    id: root

    objectName: "mainWindow"
    width: 440
    height: 480
    visible: true
    title: qsTr("Valley Player")
    flags: Qt.FramelessWindowHint | Qt.Window
    color: "transparent"

    background: Rectangle {
        objectName: "windowBackground"
        anchors.fill: parent
        radius: Theme.radiusWindow
        color: Theme.panel
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TitleBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
        }

        // M0 占位：保证窗口高度结构（TitleBar + flex 内容）已经成立。
        // M2：CoverZone 放这里；M1：NowPlaying / ProgressBar / TransportBar
        // 接到 CoverZone 下方，尺寸全部交给 Layout 自适应，禁止硬编码叠加。
        Item {
            objectName: "contentPlaceholder"
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}