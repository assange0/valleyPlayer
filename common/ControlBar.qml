import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import ValleyPlayer

/*
 * 下半区：歌曲信息 + 播放控制 + 模式/音量/添加/列表。
 * 布局尺寸沿用旧版 450x500 的固定窗口，只把重复按钮和动态作用域清掉。
 */
Rectangle {
    id: root

    signal openPlaylistRequested
    signal togglePlaylistRequested

    property bool maximized: false

    anchors.bottom: parent.bottom
    anchors.left: parent.left
    width: parent.width
    height: Theme.controlBarHeight
    color: Theme.panel
    radius: maximized ? 0 : Theme.radius

    // ---- 歌曲信息 ----
    Rectangle {
        id: songInfo
        anchors.top: timeBar.bottom
        anchors.left: parent.left
        width: parent.width * 2 / 3
        height: Theme.infoHeight
        color: "transparent"

        Label {
            id: songTitle
            anchors.left: parent.left
            anchors.leftMargin: 36
            anchors.top: parent.top
            anchors.topMargin: 20
            anchors.right: parent.right
            elide: Qt.ElideRight
            text: Player.title.length > 0 ? Player.title : qsTr("Music")
            color: Theme.ink
            font.family: Theme.fontFamily
            font.pointSize: Theme.fontTitlePoint
        }

        Label {
            id: songAuth
            anchors.top: songTitle.bottom
            anchors.topMargin: 10
            anchors.left: songTitle.left
            anchors.right: parent.right
            elide: Qt.ElideRight
            text: Player.subtitle
            color: Theme.ink2
            font.family: Theme.fontFamily
            font.pointSize: Theme.fontSubtitlePoint
        }
    }

    // ---- 喜欢 ----
    Rectangle {
        id: rightControl
        anchors.top: timeBar.bottom
        anchors.left: songInfo.right
        width: parent.width / 3
        height: Theme.infoHeight
        color: "transparent"

        IconButton {
            buttonSize: 36
            iconSize: 36
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: 30
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -15
            iconSource: Player.currentFavorite ? "qrc:/img/img/Love.svg"
                                               : "qrc:/img/img/Heart.svg"
            tooltip: Player.currentFavorite ? qsTr("取消喜欢") : qsTr("喜欢")
            onClicked: Player.toggleFavorite()
        }
    }

    // ---- 左下：添加 / 播放模式 ----
    Rectangle {
        id: leftControl
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        width: Theme.sideWidth
        height: Theme.infoHeight
        color: "transparent"

        IconButton {
            buttonSize: Theme.buttonSize
            iconSize: Theme.buttonSize
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: 20
            anchors.verticalCenter: parent.verticalCenter
            iconSource: "qrc:/img/img/Folder-Add.svg"
            tooltip: qsTr("添加音乐")
            onClicked: {
                root.openPlaylistRequested()
                fileDialog.open()
            }
        }

        IconButton {
            buttonSize: Theme.buttonSize
            iconSize: Theme.buttonSize
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: -20
            anchors.verticalCenter: parent.verticalCenter
            iconSource: root.modeIcon()
            tooltip: root.modeName()
            onClicked: Player.cyclePlaybackMode()
        }
    }

    function modeIcon() {
        switch (Player.playbackMode) {
        case Player.RepeatOnce:
            return "qrc:/img/img/Loop.svg"
        case Player.Sequential:
            return "qrc:/img/img/Sequential.svg"
        case Player.LoopAll:
            return "qrc:/img/img/ListLoop.svg"
        case Player.Shuffle:
            return "qrc:/img/img/Shuffle.svg"
        }
        return "qrc:/img/img/ListLoop.svg"
    }

    function modeName() {
        switch (Player.playbackMode) {
        case Player.RepeatOnce:
            return qsTr("单曲循环")
        case Player.Sequential:
            return qsTr("顺序播放")
        case Player.LoopAll:
            return qsTr("列表循环")
        case Player.Shuffle:
            return qsTr("随机播放")
        }
        return qsTr("列表循环")
    }

    // ---- 右下：音量 / 播放列表 ----
    Rectangle {
        id: rightBottomControl
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: Theme.sideWidth
        height: Theme.infoHeight
        color: "transparent"

        VolumeControl {
            id: volumeControl
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: -20
            anchors.verticalCenter: parent.verticalCenter
        }

        IconButton {
            buttonSize: Theme.buttonSize
            iconSize: Theme.buttonSize
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: 20
            anchors.verticalCenter: parent.verticalCenter
            iconSource: "qrc:/img/img/List.svg"
            tooltip: qsTr("播放列表")
            onClicked: root.togglePlaylistRequested()
        }
    }

    // ---- 中间：播放控制 ----
    Item {
        id: controlArea
        anchors.bottom: parent.bottom
        anchors.left: leftControl.right
        anchors.right: rightBottomControl.left
        height: Theme.infoHeight

        TransportBar {
            anchors.centerIn: parent
            width: Math.min(parent.width, 170)
            height: parent.height
        }
    }

    // ---- 时间 ----
    Label {
        id: currentTime
        anchors.left: parent.left
        anchors.leftMargin: 3
        anchors.top: timeBar.bottom
        anchors.topMargin: 3
        color: Theme.timeText
        text: Player.positionText
        font.family: Theme.fontFamily
        font.pointSize: Theme.fontTimePoint
    }

    Label {
        id: totalTime
        anchors.right: parent.right
        anchors.rightMargin: 3
        anchors.top: timeBar.bottom
        anchors.topMargin: 3
        color: Theme.timeText
        text: Player.durationText
        font.family: Theme.fontFamily
        font.pointSize: Theme.fontTimePoint
    }

    TimeBar {
        id: timeBar
    }

    FileDialog {
        id: fileDialog
        fileMode: FileDialog.OpenFiles
        title: qsTr("选择音乐")
        currentFolder: Player.musicFolder
        nameFilters: [
            qsTr("音频文件 (*.mp3 *.flac *.wav *.ogg *.opus *.m4a *.aac *.wma *.ape)"),
            qsTr("所有文件 (*)")
        ]
        onAccepted: Player.addFiles(selectedFiles)
    }
}