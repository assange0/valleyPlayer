import QtQuick
import QtQuick.Layouts
import QtQuick.Window

/*
 * TitleBar —— 32px 高的无边框窗口标题栏。
 *
 * 左：app 图标 + 名称；中：空白拖拽区；右：列表/最小化/关闭。
 * 列表键是 M3 双态的开关：checkable + checked 绑定 expanded，点击只发
 * expandToggled，具体 expanded 状态由 Main 统一管理（和 Ctrl+L 同一语义）。
 *
 * 拖动为什么用 startSystemMove()：Qt6 原生把移动交给窗口系统（Wayland 走
 * xdg-toplevel move，X11/Windows 同理），系统能正确处理多屏缩放、贴边和
 * 合成器动画；旧版手动累计鼠标 delta 再设置 window.x/y 在 Wayland 下会抖、
 * 也不能触发系统贴边，故不再使用。
 */
Item {
    id: root

    objectName: "titleBar"
    implicitHeight: 32
    property bool expanded: false
    // Windows 系统边框回退时隐藏自绘最小化/关闭（list 键与拖拽仍保留）。
    property bool showWindowButtons: true
    signal closeRequested()
    signal expandToggled()

    // Window.window 是 attached property，拿到本 Item 所在的顶层窗口。
    readonly property var targetWindow: Window.window

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Theme.spacingMd
        anchors.rightMargin: Theme.spacingSm
        spacing: Theme.spacingSm

        // ---- 左侧品牌区 ----
        RowLayout {
            spacing: Theme.spacingSm

            Image {
                objectName: "appIcon"
                source: "qrc:/qt/qml/ValleyPlayer/icons/app.svg"
                sourceSize.width: 18
                sourceSize.height: 18
                Layout.alignment: Qt.AlignVCenter
            }

            Text {
                objectName: "appTitle"
                text: qsTr("Valley Player")
                color: Theme.ink
                font.pixelSize: Theme.fontCaption
                font.weight: Theme.fontWeightSemibold
                verticalAlignment: Text.AlignVCenter
            }
        }

        // ---- 中间拖拽区：只覆盖空白部分，不抢左右按钮的点击 ----
        Item {
            id: dragArea
            objectName: "titleBarDragArea"
            Layout.fillWidth: true
            Layout.fillHeight: true

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton
                onPressed: {
                    if (root.targetWindow)
                        root.targetWindow.startSystemMove()
                }
            }
        }

        // ---- 右侧窗口控制：常驻可见，不藏进菜单/Drawer ----
        RowLayout {
            spacing: Theme.spacingXs

            IconButton {
                objectName: "listButton"
                checkable: true
                autoToggle: false
                checked: root.expanded
                iconSize: 18
                iconSource: "qrc:/qt/qml/ValleyPlayer/icons/list.svg"
                tooltip: root.expanded ? qsTr("收起列表") : qsTr("展开列表")
                onClicked: root.expandToggled()
            }

            IconButton {
                objectName: "minButton"
                visible: root.showWindowButtons
                tooltip: qsTr("最小化")
                iconSource: "qrc:/qt/qml/ValleyPlayer/icons/window-min.svg"
                iconSize: 16
                onClicked: {
                    if (root.targetWindow)
                        root.targetWindow.showMinimized()
                }
            }

            IconButton {
                objectName: "closeButton"
                visible: root.showWindowButtons
                tooltip: qsTr("关闭")
                iconSource: "qrc:/qt/qml/ValleyPlayer/icons/window-close.svg"
                iconSize: 16
                onClicked: {
                    // 关闭语义由 Main 决定：托盘可用=收托盘，否则=退出。
                    // TitleBar 只发意图，避免这个可复用组件直接结束应用。
                    root.closeRequested()
                }
            }
        }
    }
}