pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Effects

/*
 * PlaylistPanel —— expanded 态上区（M3）。
 *
 * 结构：NowPlayingStrip 64 + SearchField 36 + ListView flex + ListFooter 40。
 * 数据分两层：PlayerController.playlist（全量、持久化）与 Main 里的
 * PlaylistFilterModel（只读过滤代理）。面板只接收 filterModel/count/totalDuration
 * 等注入属性，便于组件测试与后续换数据源。
 *
 * delegate 复用：ListView 只创建可视区 + cacheBuffer 200 内的 TrackRow；
 * TrackRow 的 required property 由 model role 自动注入，滚动时复用同一批
 * Item，而不是为 1000 首一次性建对象。
 */
Item {
    id: root

    objectName: "playlistPanel"

    property var filterModel: null
    property int count: 0
    property real totalDuration: 0
    property int currentIndex: -1
    property bool playing: false
    property string title: ""
    property string artist: ""
    property url coverSource
    property bool hasCover: false
    property var favoriteUrls: []

    readonly property bool softwareRendering: GraphicsInfo.api === GraphicsInfo.Software
    readonly property int currentProxyIndex: root.filterModel && root.filterModel.proxyRow
        ? root.filterModel.proxyRow(root.currentIndex)
        : root.currentIndex

    signal playRequested(int index)
    signal removeRequested(int index)
    signal addRequested()
    signal clearRequested()
    signal collapseRequested()
    signal favoriteToggleRequested(url url)

    function sourceIndex(proxyIndex) {
        if (root.filterModel && root.filterModel.sourceRow)
            return root.filterModel.sourceRow(proxyIndex)
        return proxyIndex
    }

    function formatTotal(ms) {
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

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // ---- 当前曲缩略条：48px 封面 + 标题/歌手 + 收起 ----
        Item {
            objectName: "nowPlayingStrip"
            Layout.fillWidth: true
            Layout.preferredHeight: 64

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingMd
                anchors.rightMargin: Theme.spacingSm
                spacing: Theme.spacingMd

                Item {
                    objectName: "stripCover"
                    Layout.preferredWidth: 48
                    Layout.preferredHeight: 48
                    Layout.alignment: Qt.AlignVCenter

                    // 隐藏圆角 mask，给 48px 缩略图裁出与封面卡一致的小圆角。
                    Rectangle {
                        id: thumbMask
                        anchors.fill: parent
                        radius: Theme.radiusRow
                        color: "black"
                        visible: false
                        layer.enabled: true
                    }

                    Image {
                        id: thumbImage
                        anchors.fill: parent
                        source: root.hasCover ? root.coverSource : ""
                        fillMode: Image.PreserveAspectCrop
                        cache: false
                        asynchronous: true
                        visible: root.hasCover
                        layer.enabled: !root.softwareRendering
                        layer.effect: MultiEffect {
                            maskEnabled: true
                            maskSource: thumbMask
                            maskThresholdMin: 0.5
                        }
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: Theme.radiusRow
                        color: "transparent"
                        border.width: 1
                        border.color: root.hasCover ? Qt.rgba(0, 0, 0, 0.10)
                                                    : Qt.rgba(0, 0, 0, 0.08)
                    }

                    Rectangle {
                        anchors.fill: parent
                        radius: Theme.radiusRow
                        color: Theme.surface
                        border.width: 1
                        border.color: Qt.rgba(0, 0, 0, 0.08)
                        visible: !root.hasCover

                        Image {
                            anchors.centerIn: parent
                            width: 24
                            height: 24
                            source: "qrc:/qt/qml/ValleyPlayer/icons/app.svg"
                            sourceSize.width: 24
                            sourceSize.height: 24
                            opacity: 0.7
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 1

                    Text {
                        objectName: "stripTitle"
                        Layout.fillWidth: true
                        text: root.title.length > 0 ? root.title : qsTr("未选择曲目")
                        color: Theme.ink
                        font.pixelSize: Theme.fontBody
                        font.weight: Theme.fontWeightSemibold
                        elide: Text.ElideRight
                        wrapMode: Text.NoWrap
                        maximumLineCount: 1
                    }

                    Text {
                        objectName: "stripArtist"
                        Layout.fillWidth: true
                        text: root.artist
                        color: Theme.ink2
                        font.pixelSize: Theme.fontMicro
                        elide: Text.ElideRight
                        wrapMode: Text.NoWrap
                        maximumLineCount: 1
                    }
                }

                IconButton {
                    objectName: "collapseButton"
                    Layout.alignment: Qt.AlignVCenter
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    iconSize: 18
                    iconSource: "qrc:/qt/qml/ValleyPlayer/icons/chevron-up.svg"
                    tooltip: qsTr("收起列表")
                    onClicked: root.collapseRequested()
                }
            }
        }

        // ---- 搜索框：前缀图标 + 与 filterModel.filterText 双向同步 ----
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 36

            TextField {
                id: searchField
                objectName: "searchField"
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingMd
                anchors.rightMargin: Theme.spacingMd
                leftPadding: 30
                rightPadding: Theme.spacingSm
                placeholderText: qsTr("搜索标题或歌手")
                placeholderTextColor: Theme.ink2
                color: Theme.ink
                font.pixelSize: Theme.fontBody
                selectByMouse: true
                verticalAlignment: TextInput.AlignVCenter
                text: root.filterModel ? root.filterModel.filterText : ""

                onTextChanged: {
                    if (root.filterModel && root.filterModel.filterText !== text)
                        root.filterModel.filterText = text
                }

                background: Rectangle {
                    radius: Theme.radiusButton
                    color: Theme.surface
                    border.width: 1
                    border.color: searchField.activeFocus ? Theme.accent : Theme.pressed
                }

                Image {
                    objectName: "searchIcon"
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 16
                    height: 16
                    source: "qrc:/qt/qml/ValleyPlayer/icons/search.svg"
                    sourceSize.width: 16
                    sourceSize.height: 16
                    opacity: 0.65
                }
            }
        }

        // ---- 列表区：过滤代理 + 细粒度 model 信号 ----
        Item {
            objectName: "playlistListArea"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: listView
                objectName: "playlistView"
                anchors.fill: parent
                anchors.topMargin: Theme.spacingXs
                anchors.bottomMargin: Theme.spacingXs
                clip: true
                model: root.filterModel
                cacheBuffer: 200
                spacing: 0
                boundsBehavior: Flickable.StopAtBounds

                delegate: TrackRow {
                    width: listView.width
                    current: index === root.currentProxyIndex
                    playing: root.playing
                    favorite: root.favoriteUrls.indexOf(url.toString()) >= 0
                    onPlayRequested: function(trackIndex) {
                        root.playRequested(root.sourceIndex(trackIndex))
                    }
                    onRemoveRequested: function(trackIndex) {
                        root.removeRequested(root.sourceIndex(trackIndex))
                    }
                    onFavoriteToggleRequested: function(trackUrl) {
                        root.favoriteToggleRequested(trackUrl)
                    }
                }

                ScrollIndicator.vertical: ScrollIndicator {
                    objectName: "listScrollIndicator"
                }
            }

            Text {
                objectName: "playlistEmptyText"
                anchors.centerIn: parent
                visible: listView.count === 0
                text: root.filterModel && root.filterModel.filterText.length > 0
                    ? qsTr("没有匹配的曲目")
                    : qsTr("列表为空")
                color: Theme.ink2
                font.pixelSize: Theme.fontCaption
            }
        }

        // ---- 脚栏：添加 / 清空 / 统计 ----
        Item {
            objectName: "listFooter"
            Layout.fillWidth: true
            Layout.preferredHeight: 40

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.spacingMd
                anchors.rightMargin: Theme.spacingMd
                spacing: Theme.spacingXs

                IconButton {
                    objectName: "footerAddButton"
                    Layout.preferredWidth: 24
                    Layout.preferredHeight: 24
                    iconSize: 16
                    iconSource: "qrc:/qt/qml/ValleyPlayer/icons/folder-add.svg"
                    tooltip: qsTr("添加文件")
                    onClicked: root.addRequested()
                }

                IconButton {
                    objectName: "footerClearButton"
                    Layout.preferredWidth: 24
                    Layout.preferredHeight: 24
                    iconSize: 16
                    iconSource: "qrc:/qt/qml/ValleyPlayer/icons/trash.svg"
                    tooltip: qsTr("清空播放列表")
                    onClicked: root.clearRequested()
                }

                Item {
                    Layout.fillWidth: true
                }

                Text {
                    objectName: "footerSummary"
                    Layout.alignment: Qt.AlignVCenter
                    text: qsTr("共 %1 首 · 总时长 %2")
                        .arg(root.count)
                        .arg(root.formatTotal(root.totalDuration))
                    color: Theme.ink2
                    font.pixelSize: Theme.fontMicro
                }
            }
        }
    }
}