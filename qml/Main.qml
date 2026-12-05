pragma ComponentBehavior: Bound

import QtQuick
// Controls 必须起别名：它自带一个 ProgressBar，会与本模块的 ProgressBar 重名。
import QtQuick.Controls as Controls
import QtQuick.Layouts
import Qt.labs.platform as Platform
import QtCore

/*
 * Main —— 无边框双态窗口（M3）。
 *
 * mini 440×480：TitleBar / CoverZone / NowPlaying / ProgressBar / TransportBar。
 * expanded 440×760：上区换成 PlaylistPanel（缩略条+搜索+列表+脚栏），
 * NowPlaying 整行隐藏，下区播放控制共用。
 *
 * 双态用 Settings(category:"window") 持久化 expanded/x/y；高度用
 * NumberAnimation 220ms OutCubic。ready 在 Component.onCompleted 后才置 true，
 * 否则 QtCore.Settings 恢复 expanded=true 时会从 480 动画到 760（启动闪烁）。
 *
 * QML 只做展示：播放状态全部来自 PlayerController 单例。搜索用
 * PlaylistFilterModel 代理，歌单本身仍是 PlayerController.playlist，避免
 * 过滤后的 index 与真实播放下标错位。
 */
Controls.ApplicationWindow {
    id: root

    objectName: "mainWindow"
    width: 440
    height: root.expanded ? 760 : 480
    property bool expanded: false
    property bool ready: false
    property bool trayAvailable: false
    // Windows 个别驱动/远程桌面下透明无边框会出现黑底/阴影伪影；环境变量
    // VALLEYPLAYER_NATIVE_FRAME=1 时退回系统边框（QML 无 qEnvironmentVariableIsSet，
    // 由 AppInfo.nativeFrameFallback 读取）。Linux/macOS 永远走无边框分支。
    readonly property bool nativeFrame: Qt.platform.os === "windows"
        && AppInfo.nativeFrameFallback
    visible: true
    title: qsTr("Valley Player")
    flags: root.nativeFrame ? Qt.Window
                            : (Qt.FramelessWindowHint | Qt.Window)
    color: root.nativeFrame ? Theme.panel : "transparent"

    Behavior on height {
        enabled: root.ready
        NumberAnimation {
            duration: 220
            easing.type: Easing.OutCubic
        }
    }

    Component.onCompleted: root.ready = true

    Settings {
        id: windowSettings
        category: "window"
        property alias expanded: root.expanded
        property alias x: root.x
        property alias y: root.y
    }

    background: Rectangle {
        objectName: "windowBackground"
        anchors.fill: parent
        radius: root.nativeFrame ? 0 : Theme.radiusWindow
        color: Theme.panel
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TitleBar {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            expanded: root.expanded
            showWindowButtons: !root.nativeFrame
            onExpandToggled: root.expanded = !root.expanded
            onCloseRequested: root.closeWindow()
        }

        // 上区双态：StackLayout 只显示当前页，且两页都保持自己的布局尺寸。
        StackLayout {
            objectName: "upperStack"
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.expanded ? 1 : 0

            CoverZone {
                Layout.fillWidth: true
                Layout.fillHeight: true
                coverSource: PlayerController.hasCover
                    ? "image://cover/" + PlayerController.currentIndex
                    : ""
                empty: PlayerController.playlist.count === 0
                loading: PlayerController.loading
                onAddRequested: fileDialog.open()
                onExpandRequested: root.expanded = true
            }

            PlaylistPanel {
                Layout.fillWidth: true
                Layout.fillHeight: true
                filterModel: playlistFilterModel
                count: PlayerController.playlist.count
                totalDuration: PlayerController.playlist.totalDuration
                currentIndex: PlayerController.currentIndex
                playing: PlayerController.playing
                title: PlayerController.title
                artist: PlayerController.artist
                coverSource: PlayerController.hasCover
                    ? "image://cover/" + PlayerController.currentIndex
                    : ""
                hasCover: PlayerController.hasCover
                favoriteUrls: PlayerController.favoriteUrls

                onPlayRequested: function(index) { PlayerController.playIndex(index) }
                onRemoveRequested: function(index) { PlayerController.playlist.removeAt(index) }
                onAddRequested: fileDialog.open()
                onClearRequested: confirmDialog.open()
                onCollapseRequested: root.expanded = false
                onFavoriteToggleRequested: function(trackUrl) {
                    PlayerController.toggleFavorite(trackUrl)
                }
            }
        }

        NowPlaying {
            Layout.fillWidth: true
            Layout.preferredHeight: root.expanded ? 0 : 56
            visible: !root.expanded
            title: PlayerController.title
            artist: PlayerController.artist
            hasTrack: PlayerController.currentIndex >= 0
            favorite: PlayerController.favoriteUrls.indexOf(
                PlayerController.currentUrl.toString()) >= 0
            onFavoriteToggled: PlayerController.toggleFavorite(PlayerController.currentUrl)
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

    // 过滤代理与全量歌单分离：filtered index 只用于 UI 行；PlaylistPanel
    // 在发 playRequested/removeRequested 前用 sourceRow() 换回真实歌单行号。
    PlaylistFilterModel {
        id: playlistFilterModel
        objectName: "playlistFilterModel"
        sourceModel: PlayerController.playlist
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

    // ---- §4.4 快捷键 ----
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
        sequence: "Ctrl+L"
        autoRepeat: false
        onActivated: root.expanded = !root.expanded
    }

    Shortcut {
        sequence: "Esc"
        enabled: root.expanded
        autoRepeat: false
        onActivated: root.expanded = false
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

    // ---- 清空确认 ----
    ConfirmDialog {
        id: confirmDialog
        count: PlayerController.playlist.count
        onCleared: PlayerController.playlist.clear()
    }

    // ---- 整窗拖拽加歌（EmptyState 的“拖入”从 M3 起名副其实）----
    DropArea {
        id: dropArea
        objectName: "dropArea"
        anchors.fill: parent
        z: 60
        keys: ["text/uri-list"]

        onDropped: function(drop) {
            const first = PlayerController.playlist.addUrls(drop.urls)
            if (first >= 0 && PlayerController.currentIndex < 0)
                PlayerController.playIndex(first)
        }
    }

    Rectangle {
        objectName: "dropOverlay"
        anchors.fill: parent
        z: 50
        visible: dropArea.containsDrag
        color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.10)
        radius: Theme.radiusWindow
        border.width: 2
        border.color: Theme.accent

        Text {
            anchors.centerIn: parent
            text: qsTr("松开添加")
            color: Theme.ink
            font.pixelSize: Theme.fontBody
            font.weight: Theme.fontWeightSemibold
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
        // 84 transport + 28 progress + 8 gap：Toast 浮在进度条上方，不再压住它。
        anchors.bottomMargin: 120
    }
}
