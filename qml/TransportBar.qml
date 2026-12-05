import QtQuick
import QtQuick.Layouts

/*
 * TransportBar —— 底部传输栏（h84）。
 *
 * 组件只接收 playing/loopMode/volume/muted 属性并发出意图信号，不直接引用
 * PlayerController；Main 负责绑定，QML 测试可以直接构造它。
 * 中间圆形播放键用 56px surface 底板 + 内嵌 IconButton，保留旧版“圆形播放”
 * 的形态基因，但图标/状态全部由 Theme 与 IconButton 统一。
 */
Item {
    id: root

    objectName: "transportBar"
    implicitHeight: 84

    property bool playing: false
    property int loopMode: 0
    property real volume: 0.7
    property bool muted: false

    signal addRequested()
    signal loopCycled()
    signal prevRequested()
    signal nextRequested()
    signal toggleRequested()
    signal volumeChangeRequested(real value)
    signal muteToggleRequested()

    function loopModeText(mode) {
        switch (mode) {
        case 1:
            return qsTr("列表循环")
        case 2:
            return qsTr("单曲循环")
        case 3:
            return qsTr("随机播放")
        default:
            return qsTr("顺序播放")
        }
    }

    function loopIcon(mode) {
        switch (mode) {
        case 1:
            return "qrc:/qt/qml/ValleyPlayer/icons/repeat.svg"
        case 2:
            return "qrc:/qt/qml/ValleyPlayer/icons/repeat-one.svg"
        case 3:
            return "qrc:/qt/qml/ValleyPlayer/icons/shuffle.svg"
        default:
            return "qrc:/qt/qml/ValleyPlayer/icons/sequential.svg"
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacingLg
        anchors.rightMargin: Theme.spacingLg
        spacing: Theme.spacingSm

        // 左侧：添加 + 循环模式
        RowLayout {
            spacing: Theme.spacingXs
            Layout.alignment: Qt.AlignVCenter

            IconButton {
                objectName: "addButton"
                iconSize: 18
                iconSource: "qrc:/qt/qml/ValleyPlayer/icons/folder-add.svg"
                tooltip: qsTr("添加文件")
                onClicked: root.addRequested()
            }

            IconButton {
                objectName: "loopButton"
                iconSize: 18
                iconSource: root.loopIcon(root.loopMode)
                tooltip: qsTr("循环：%1").arg(root.loopModeText(root.loopMode))
                onClicked: root.loopCycled()
            }
        }

        Item {
            Layout.fillWidth: true
        }

        // 中间：上一首 / 圆形播放 / 下一首
        RowLayout {
            spacing: Theme.spacingMd
            Layout.alignment: Qt.AlignVCenter

            IconButton {
                objectName: "prevButton"
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                iconSize: 20
                iconSource: "qrc:/qt/qml/ValleyPlayer/icons/previous.svg"
                tooltip: qsTr("上一首")
                onClicked: root.prevRequested()
            }

            Rectangle {
                objectName: "playCircle"
                implicitWidth: 56
                implicitHeight: 56
                Layout.preferredWidth: 56
                Layout.preferredHeight: 56
                radius: 28
                color: Theme.surface
                border.width: 1
                border.color: Theme.pressed
                Layout.alignment: Qt.AlignVCenter

                IconButton {
                    objectName: "playButton"
                    anchors.centerIn: parent
                    width: 44
                    height: 44
                    iconSize: 24
                    iconSource: root.playing
                        ? "qrc:/qt/qml/ValleyPlayer/icons/pause.svg"
                        : "qrc:/qt/qml/ValleyPlayer/icons/play.svg"
                    tooltip: root.playing ? qsTr("暂停") : qsTr("播放")
                    onClicked: root.toggleRequested()
                }
            }

            IconButton {
                objectName: "nextButton"
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                iconSize: 20
                iconSource: "qrc:/qt/qml/ValleyPlayer/icons/next.svg"
                tooltip: qsTr("下一首")
                onClicked: root.nextRequested()
            }
        }

        Item {
            Layout.fillWidth: true
        }

        VolumeControl {
            Layout.alignment: Qt.AlignVCenter
            volume: root.volume
            muted: root.muted
            onVolumeChangeRequested: function(value) {
                root.volumeChangeRequested(value)
            }
            onMuteToggled: root.muteToggleRequested()
        }
    }
}