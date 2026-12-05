import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts

/*
 * TrackRow —— 展开态歌单行（h44）。
 *
 * required property 由 ListView 按 model role 自动注入（title/artist/url/duration）
 * 以及 index；这样 TrackRow 不感知 PlaylistModel/FilterModel，组件测试可直接
 * 构造一行，不需要真实播放器。
 *
 * 交互：双击播放；hover 才显示删除键；右键弹“播放/删除”。删除键用 IconButton
 * 而不是手写 MouseArea，保证 tooltip/hover/pressed 与全局一致。
 */
Item {
    id: root

    objectName: "trackRow"
    implicitHeight: 44

    required property int index
    required property url url
    required property string title
    required property string artist
    required property int duration

    property bool current: false
    property bool playing: false
    property bool favorite: false

    signal playRequested(int index)
    signal removeRequested(int index)
    signal favoriteToggleRequested(url url)

    readonly property bool hovered: rowMouse.containsMouse

    function formatDuration(ms) {
        if (!ms || ms <= 0)
            return "00:00"
        let totalSeconds = Math.floor(ms / 1000)
        const hours = Math.floor(totalSeconds / 3600)
        totalSeconds %= 3600
        const minutes = Math.floor(totalSeconds / 60)
        const seconds = totalSeconds % 60
        const pad = function(value) { return value < 10 ? "0" + value : "" + value }
        return hours > 0
            ? hours + ":" + pad(minutes) + ":" + pad(seconds)
            : pad(minutes) + ":" + pad(seconds)
    }

    // 行背景：当前曲/悬停都用同一种极淡薄膜，避免两条视觉语义打架。
    Rectangle {
        objectName: "rowBackground"
        anchors.fill: parent
        radius: Theme.radiusRow
        color: root.current || root.hovered ? Theme.hover : "transparent"

        // 与 IconButton 共用 120ms 过渡：列表行/按钮的 hover 节奏一致。
        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }

    // 当前曲左侧 3px accent 指示条。
    Rectangle {
        objectName: "currentIndicator"
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        width: 3
        height: 20
        radius: 1.5
        color: Theme.accent
        visible: root.current
    }

    // 行级鼠标区放在内容之下、删除键之上：空白处双击播放，右键弹菜单，
    // 删除键自己的 MouseArea 优先接收点击，不会误触播放。
    MouseArea {
        id: rowMouse
        objectName: "rowMouseArea"
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onDoubleClicked: root.playRequested(root.index)
        onClicked: function(mouse) {
            if (mouse.button === Qt.RightButton)
                contextMenu.popup()
        }
    }

    Column {
        anchors.left: parent.left
        anchors.leftMargin: Theme.spacingMd + Theme.spacingXs
        // 右侧固定让出“时长 42 + 间距 + 删除 24”的空间，避免跨 RowLayout
        // 子项做 anchor（QML 不允许锚到非 sibling）。
        anchors.right: parent.right
        anchors.rightMargin: 82
        anchors.verticalCenter: parent.verticalCenter
        spacing: 1

        Text {
            objectName: "trackTitle"
            width: parent.width
            text: root.title.length > 0 ? root.title : qsTr("未知曲目")
            color: Theme.ink
            font.pixelSize: Theme.fontBody
            font.weight: root.current ? Theme.fontWeightSemibold : Font.Normal
            elide: Text.ElideRight
            wrapMode: Text.NoWrap
            maximumLineCount: 1
        }

        Text {
            objectName: "trackArtist"
            width: parent.width
            text: root.artist
            color: Theme.ink2
            font.pixelSize: Theme.fontMicro
            elide: Text.ElideRight
            wrapMode: Text.NoWrap
            maximumLineCount: 1
        }
    }

    RowLayout {
        anchors.right: parent.right
        anchors.rightMargin: Theme.spacingSm
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.spacingXs

        Rectangle {
            id: playingDot
            objectName: "playingDot"
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 4
            Layout.preferredHeight: 4
            radius: 2
            color: Theme.accent
            visible: root.playing && root.current
            opacity: 1.0
        }

        Text {
            id: durationText
            objectName: "trackDuration"
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 42
            text: root.formatDuration(root.duration)
            color: Theme.ink2
            font.pixelSize: Theme.fontMicro
            horizontalAlignment: Text.AlignRight
        }

        IconButton {
            objectName: "removeButton"
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
            iconSize: 14
            iconSource: "qrc:/qt/qml/ValleyPlayer/icons/minus.svg"
            tooltip: qsTr("从列表移除")
            visible: root.hovered
            onClicked: root.removeRequested(root.index)
        }
    }

    // 只有“当前曲正在播放”才跑呼吸动画；暂停/非当前行不占动画帧。
    SequentialAnimation {
        id: playingPulse
        running: root.playing && root.current
        loops: Animation.Infinite
        NumberAnimation {
            target: playingDot
            property: "opacity"
            to: 0.4
            duration: 700
            easing.type: Easing.InOutSine
        }
        NumberAnimation {
            target: playingDot
            property: "opacity"
            to: 1.0
            duration: 700
            easing.type: Easing.InOutSine
        }
    }

    Controls.Menu {
        id: contextMenu
        objectName: "trackMenu"

        Controls.MenuItem {
            objectName: "playMenuItem"
            text: qsTr("播放")
            onTriggered: root.playRequested(root.index)
        }

        Controls.MenuItem {
            objectName: "removeMenuItem"
            text: qsTr("删除")
            onTriggered: root.removeRequested(root.index)
        }

        Controls.MenuItem {
            objectName: "favoriteMenuItem"
            text: root.favorite ? qsTr("取消收藏") : qsTr("收藏")
            onTriggered: root.favoriteToggleRequested(root.url)
        }
    }
}