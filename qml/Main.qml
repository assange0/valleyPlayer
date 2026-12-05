import QtQuick
// Controls 必须起别名：它自带一个 ProgressBar，会与本模块的 ProgressBar 重名。
import QtQuick.Controls as Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform
import QtCore

/*
 * Main —— 无边框 + 透明背景的迷你窗（M1 播放闭环）。
 *
 * 结构：
 *   TitleBar 32
 *   CoverZone 占位（M2：封面 + MultiEffect 模糊 + scrim）
 *   NowPlaying 56 / ProgressBar 28 / TransportBar 84
 *
 * QML 只做展示：播放状态全部来自 PlayerController 单例，组件本身只收属性、
 * 发意图信号。FileDialog 负责原生多选添加，Toast 独立展示错误。
 * M0 的占位区换成真实的播放控制，但 CoverZone 仍是占位，等 M2 做视觉。
 */
Controls.ApplicationWindow {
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

        // M2 在这里放 CoverZone：封面圆角卡 + MultiEffect 模糊 + scrim。
        // M1 先保留 flex 占位，保证标题栏/播放区高度结构正确。
        Item {
            objectName: "coverZonePlaceholder"
            Layout.fillWidth: true
            Layout.fillHeight: true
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

    // 快捷键只做 M1 门禁要求的两项；其余（seek/音量/N/P/M/Ctrl+L）
    // 按 §4.4 在 M2/M3 补齐，避免现在出现“有提示但无实现”的键。
    Shortcut {
        sequence: "Space"
        autoRepeat: false
        onActivated: PlayerController.toggle()
    }

    Shortcut {
        sequence: "Ctrl+O"
        autoRepeat: false
        onActivated: fileDialog.open()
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