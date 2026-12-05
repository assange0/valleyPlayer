pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Effects

/*
 * CoverZone —— 迷你窗上区：封面卡 + 环境模糊光 + scrim + 空态/加载态。
 *
 * 属性注入：Main 传 coverSource/empty/loading，组件不直接依赖 PlayerController，
 * L2 测试可以构造任意状态。
 *
 * 背景光为什么用「隐藏 Image + MultiEffect」：MultiEffect 需要一个 layer
 * 纹理作为 source；图片本身不直接显示，只提供像素。模糊参数固定（blurMax:32,
 * blur:1.0）且不绑定任何动画——每轨封面只生成一次纹理，避免每帧重算模糊。
 *
 * 封面卡为什么用 layer.effect + maskSource：矩形 Image 本身没有圆角，
 * MultiEffect 的 mask 用一张隐藏的圆角 Rectangle 的 alpha 纹理裁切图片，
 * 得到真正的圆角封面，而不是给 Rectangle 加 radius 这种“只圆背景不裁图”。
 *
 * 软件渲染（QT_QUICK_BACKEND=software / GraphicsInfo.api === Software）：
 * MultiEffect 不可用，隐藏环境模糊与 scrim，退回纯色 panel 背景；封面图的
 * layer 也关闭，保证不产生 shader 相关错误。
 */
Item {
    id: root

    objectName: "coverZone"
    property url coverSource
    property bool empty: false
    property bool loading: false
    signal addRequested()
    signal expandRequested()

    readonly property bool softwareRendering: GraphicsInfo.api === GraphicsInfo.Software
    readonly property bool hasCover: coverArt.status === Image.Ready
    readonly property real cardSize: Math.max(96, Math.min(root.width - Theme.spacingXl * 2,
                                                          root.height - Theme.spacingXl * 2,
                                                          260))

    // 底色：空态用深色，保证 darkInk 文案可读；有内容时是浅色 panel，
    // 软件渲染/无封面时同样由它兜底。
    Rectangle {
        id: backdrop
        objectName: "coverBackdrop"
        anchors.fill: parent
        color: root.empty ? Theme.ink : Theme.panel
    }

    // ---- 环境光：隐藏的封面 source + 固定参数的 MultiEffect 模糊 ----
    Image {
        id: blurSource
        anchors.fill: parent
        source: root.coverSource
        fillMode: Image.PreserveAspectCrop
        cache: false
        asynchronous: true
        visible: false
        layer.enabled: true
    }

    MultiEffect {
        id: ambientBlur
        objectName: "ambientBlur"
        anchors.fill: parent
        source: blurSource
        visible: !root.empty && !root.softwareRendering && blurSource.status === Image.Ready
        blurEnabled: true
        blurMax: 32
        blur: 1.0
        autoPaddingEnabled: false
    }

    // ---- scrim：模糊图上的黑色渐变，保证上区文字可读 ----
    Rectangle {
        id: scrim
        objectName: "scrim"
        anchors.fill: parent
        visible: !root.empty && !root.softwareRendering && blurSource.status === Image.Ready
        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.scrimTop }
            GradientStop { position: 1.0; color: Theme.scrimBottom }
        }
    }

    // ---- 中央圆角封面卡 ----
    Rectangle {
        id: coverCard
        objectName: "coverCard"
        anchors.centerIn: parent
        visible: !root.empty
        width: root.cardSize
        height: root.cardSize
        radius: Theme.radiusCard
        color: Theme.panel
        border.width: 1
        // 无封面时封面卡是浅色 panel，白 18% 边框在浅底上不可见；
        // 改用黑 8% 保证占位卡仍有清晰边界。
        border.color: root.hasCover ? Qt.rgba(1, 1, 1, 0.18)
                                    : Qt.rgba(0, 0, 0, 0.08)

        // 隐藏的圆角 mask，开启 layer 后由 MultiEffect 读取它的 alpha。
        Rectangle {
            id: coverMask
            anchors.fill: parent
            radius: Theme.radiusCard
            color: "black"
            visible: false
            layer.enabled: true
        }

        Image {
            id: coverArt
            objectName: "coverArt"
            anchors.fill: parent
            source: root.coverSource
            fillMode: Image.PreserveAspectCrop
            cache: false
            asynchronous: true
            visible: status === Image.Ready
            layer.enabled: !root.softwareRendering
            layer.effect: MultiEffect {
                maskEnabled: true
                maskSource: coverMask
                maskThresholdMin: 0.5
            }
        }

        // 边框覆盖在图片之上，软件渲染（无 mask）时也能看到圆角轮廓。
        Rectangle {
            anchors.fill: parent
            radius: Theme.radiusCard
            color: "transparent"
            border.width: 1
            border.color: root.hasCover ? Qt.rgba(1, 1, 1, 0.22) : "transparent"
        }

        // 无封面：panel 底 + app.svg 占位。
        Image {
            id: placeholder
            objectName: "coverPlaceholder"
            anchors.centerIn: parent
            width: 64
            height: 64
            source: "qrc:/qt/qml/ValleyPlayer/icons/app.svg"
            sourceSize.width: 64
            sourceSize.height: 64
            opacity: 0.7
            visible: !root.hasCover
        }

        // loading：封面卡上盖一层半透明底，BusyIndicator + 文案用 darkInk。
        Rectangle {
            id: loadingOverlay
            anchors.fill: parent
            radius: Theme.radiusCard
            color: Qt.rgba(0, 0, 0, 0.45)
            visible: root.loading && !root.empty

            Item {
                objectName: "loadingIndicator"
                anchors.centerIn: parent
                width: 120
                height: 64
                visible: root.loading && !root.empty

                Column {
                    anchors.centerIn: parent
                    spacing: Theme.spacingXs

                    Item {
                        width: 120
                        height: 28
                        BusyIndicator {
                            anchors.centerIn: parent
                            running: root.loading
                            width: 28
                            height: 28
                            palette.dark: Theme.accent
                        }
                    }

                    Text {
                        width: 120
                        text: qsTr("加载中…")
                        color: Theme.darkInk
                        font.pixelSize: Theme.fontCaption
                        horizontalAlignment: Text.AlignHCenter
                    }
                }
            }
        }

        // 点击封面卡展开列表（§4.1 的“点击封面”入口）；空态时卡片隐藏，
        // EmptyState 的添加按钮不受影响。
        MouseArea {
            objectName: "coverCardMouseArea"
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton
            cursorShape: Qt.PointingHandCursor
            onClicked: root.expandRequested()
        }
    }

    EmptyState {
        anchors.fill: parent
        visible: root.empty
        onAddRequested: root.addRequested()
    }
}