pragma ComponentBehavior: Bound

import QtQuick
// Controls 必须起别名：它自带一个 ProgressBar，会与本模块的 ProgressBar 重名。
import QtQuick.Controls as Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform
import QtCore

/*
 * Main —— 无边框 + 透明背景的迷你窗（M2 完整 UI）。
 *
 * 结构：
 *   TitleBar 32
 *   CoverZone flex（封面 + MultiEffect 模糊环境光 + scrim + 空态/加载态）
 *   NowPlaying 56 / ProgressBar 28 / TransportBar 84
 *
 * QML 只做展示：播放状态全部来自 PlayerController 单例，组件本身只收属性、
 * 发意图信号。FileDialog 负责原生多选添加，Toast 独立展示错误；关闭键的
 * 托盘/退出语义集中在本文件，TitleBar 只发 closeRequested。
 */
Controls.ApplicationWindow {
    id: root

    objectName: "mainWindow"
    width: 440
    height: 480
    property bool trayAvailable: false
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
            onCloseRequested: root.closeWindow()
        }

        CoverZone {
            Layout.fillWidth: true
            Layout.fillHeight: true
            coverSource: PlayerController.hasCover
                ? "image://cover/" + PlayerController.currentIndex
                : ""
            empty: PlayerController.playlist.count === 0
            loading: PlayerController.loading
            onAddRequested: fileDialog.open()
        }

        NowPlaying {
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            title: PlayerController.title
            artist: PlayerController.artist
        }

        ProgressBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            position: PlayerController.position
            duration: PlayerController.duration
            seekable: PlayerController.seekable
            onSeekRequested: function(ms) {
                PlayerController.seek(ms)
            }
        }

        TransportBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 84
            playing: PlayerController.playing
            loopMode: PlayerController.loopMode
            volume: PlayerController.volume
            muted: PlayerController.muted

            onAddRequested: fileDialog.open()
            onLoopCycled: PlayerController.cycleLoopMode()
            onPrevRequested: PlayerController.previous()
            onNextRequested: PlayerController.next()
            onToggleRequested: PlayerController.toggle()
            onVolumeChangeRequested: function(value) {
                PlayerController.volume = value
                // 拖动音量通常隐含“我要听声音”，顺手解除静音。
                if (PlayerController.muted && value > 0)
                    PlayerController.muted = false
            }
            onMuteToggleRequested: PlayerController.muted = !PlayerController.muted
        }
    }

    // ---- 窗口语义：托盘可用则收托盘；不可用则关闭=退出、Ctrl+W=最小化 ----
    function closeWindow() {
        // GNOME 无 AppIndicator 扩展时 SystemTrayIcon.available === false，
        // 此时把窗口 hide 会让用户找不回来，必须退化为真正退出/最小化。
        if (root.trayAvailable)
            root.hide()
        else
            Qt.quit()
    }

    function hideToTrayOrMinimize() {
        if (root.trayAvailable)
            root.hide()
        else
            root.showMinimized()
    }

    // ---- §4.4 快捷键（Ctrl+L / Esc 的展开态属于 M3）----
    Shortcut {
        sequence: "Space"
        autoRepeat: false
        onActivated: PlayerController.toggle()
    }

    Shortcut {
        sequence: "Left"
        autoRepeat: false
        onActivated: PlayerController.seek(PlayerController.position - 5000)
    }

    Shortcut {
        sequence: "Right"
        autoRepeat: false
        onActivated: PlayerController.seek(PlayerController.position + 5000)
    }

    Shortcut {
        sequence: "Up"
        autoRepeat: false
        onActivated: PlayerController.volume = PlayerController.volume + 0.05
    }

    Shortcut {
        sequence: "Down"
        autoRepeat: false
        onActivated: PlayerController.volume = PlayerController.volume - 0.05
    }

    Shortcut {
        sequence: "M"
        autoRepeat: false
        onActivated: PlayerController.muted = !PlayerController.muted
    }

    Shortcut {
        sequence: "N"
        autoRepeat: false
        onActivated: PlayerController.next()
    }

    Shortcut {
        sequence: "P"
        autoRepeat: false
        onActivated: PlayerController.previous()
    }

    Shortcut {
        sequence: "Ctrl+O"
        autoRepeat: false
        onActivated: fileDialog.open()
    }

    Shortcut {
        sequence: "Ctrl+W"
        autoRepeat: false
        onActivated: root.hideToTrayOrMinimize()
    }

    Shortcut {
        sequence: "Ctrl+Q"
        autoRepeat: false
        onActivated: Qt.quit()
    }

    // ---- 托盘：先判断宿主是否 QApplication，再懒加载 labs.platform 组件 ----
    // qmltestrunner / 截图工具是 QGuiApplication，直接实例化 SystemTrayIcon
    // 会因为没有 QtWidgets 回退而打印 "No native SystemTrayIcon" 的 QCRITICAL。
    // Loader 在测试里不激活，app 里激活；available 仍由平台决定。
    Loader {
        id: trayLoader
        active: AppInfo.systemTraySupported
        sourceComponent: Component {
            Platform.SystemTrayIcon {
                objectName: "trayIcon"
                visible: available
                Component.onCompleted: root.trayAvailable = available
                icon.source: "qrc:/qt/qml/ValleyPlayer/icons/app.svg"
                tooltip: qsTr("Valley Player")

                menu: Platform.Menu {
                    Platform.MenuItem {
                        text: PlayerController.playing ? qsTr("暂停") : qsTr("播放")
                        onTriggered: PlayerController.toggle()
                    }
                    Platform.MenuItem {
                        text: qsTr("下一首")
                        onTriggered: PlayerController.next()
                    }
                    Platform.MenuItem {
                        text: qsTr("退出")
                        onTriggered: Qt.quit()
                    }
                }

                onActivated: function(reason) {
                    if (reason === Platform.SystemTrayIcon.Trigger
                            || reason === Platform.SystemTrayIcon.DoubleClick) {
                        root.show()
                        root.raise()
                        root.requestActivate()
                    }
                }
            }
        }
    }

    // Qt.labs.platform 的原生 FileDialog：多选音频文件。M1 用 files（list<url>），
    // 选中后加到 controller 持有的 playlist；若当前无曲目则播放第一首新增曲。
    Platform.FileDialog {
        id: fileDialog
        objectName: "fileDialog"
        title: qsTr("添加音频文件")
        fileMode: Platform.FileDialog.OpenFiles
        nameFilters: [
            qsTr("音频文件 (*.mp3 *.flac *.wav *.ogg *.ape *.wma *.m4a)"),
            qsTr("所有文件 (*)")
        ]
        // labs.platform 的属性名是 folder（不是 QtQuick.Dialogs 的 currentFolder）。
        folder: "file://" + StandardPaths.writableLocation(StandardPaths.MusicLocation)

        onAccepted: {
            const first = PlayerController.playlist.addUrls(fileDialog.files)
            if (first >= 0 && PlayerController.currentIndex < 0)
                PlayerController.playIndex(first)
        }
    }

    // 错误是独立展示位：errorString 变化才弹 Toast，不占用歌手文本。
    Connections {
        target: PlayerController
        function onErrorChanged() {
            if (PlayerController.errorString.length > 0)
                toast.show(PlayerController.errorString)
        }
    }

    Toast {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 92
    }
}