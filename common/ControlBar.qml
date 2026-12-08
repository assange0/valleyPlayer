import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

import ValleyPlayer


// 下半区
Rectangle {
    id: root
    anchors.bottom: parent.bottom
    anchors.left: parent.left
    width: parent.width
    height: 230
    color: "#f5f5f5"
    radius: 10

    // 歌曲信息
    Rectangle {
        id: songInfo
        anchors.top: timeBar.bottom
        anchors.left: parent.left
        width: parent.width * 2 / 3
        height: 109
        color: "transparent"

        Label {
            id: songTitle
            anchors.left: parent.left
            anchors.leftMargin: 36
            anchors.top: parent.top
            anchors.topMargin: 20
            anchors.right: parent.right
            elide: Qt.ElideRight
            text: Player.title || qsTr("Music")
            font.family: {
                "Droid Sans"
                "Noto Sans CJK SC"
                "微软雅黑"
            }
            font.pointSize: 24
        }

        Label {
            id: songAuth
            anchors.top: songTitle.bottom
            anchors.topMargin: 10
            anchors.left: songTitle.left
            anchors.right: parent.right
            elide: Qt.ElideRight
            text: Player.subtitle
            font.family: {
                "Droid Sans"
                "Noto Sans CJK SC"
                "微软雅黑"
            }
            color: "#888888"
            font.pointSize: 10
        }
    }

    // 右上方控制区域
    Rectangle {
        id: rtControl
        anchors.top: timeBar.bottom
        anchors.left: songInfo.right
        width: parent.width / 3
        height: 109
        color: "transparent"

        Rectangle {
            id: favIcon
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: 30
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -15
            width: 36
            height: 36
            radius: 4
            color: "transparent"

            Image {
                id: loveMusic
                anchors.fill: parent
                source: Player.currentFavorite ? "qrc:/img/img/Love.svg" : "qrc:/img/img/Heart.svg"
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: favIcon.color = "#dfdfdf"
                    onExited: favIcon.color = "transparent"
                    onPressed: favIcon.color = "#cccccc"
                    onReleased: favIcon.color = "#dfdfdf"
                    onClicked: Player.toggleFavorite()
                }
            }
        }
    }

    // 左下方设置区域
    Rectangle {
        id: lbControl
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        width: 140
        height: 109
        radius: 10
        color: "transparent"

        // 添加音乐
        Rectangle {
            id: addListArea
            width: 32
            height: 32
            radius: 4
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: 20
            anchors.verticalCenter: parent.verticalCenter
            color: "transparent"
            Image {
                id: folderIcons
                anchors.fill: parent
                source: "qrc:/img/img/Folder-Add.svg"
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: addListArea.color = "#dfdfdf"
                    onExited: addListArea.color = "transparent"
                    onPressed: addListArea.color = "#cccccc"
                    onReleased: addListArea.color = "#dfdfdf"
                    onClicked: {
                        mainWindow.openPlaylist()
                        fileDialog.open()
                    }
                }
            }
        }

        Rectangle {
            id: loopIconArea
            width: 32
            height: 32
            radius: 4
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: -20
            anchors.verticalCenter: parent.verticalCenter
            color: "transparent"

            Image {
                id: loopIcon
                anchors.fill: parent
                source: {
                    switch (Player.playbackMode) {
                    case 1: return "qrc:/img/img/Loop.svg"   // 单曲循环
                    case 2: return "qrc:/img/img/ListLoop.svg"     // 顺序播放
                    case 3: return "qrc:/img/img/Sequential.svg"     // 列表循环
                    case 4: return "qrc:/img/img/Shuffle.svg"  // 随机播放
                    }
                    return "qrc:/img/img/Loop.svg"
                }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: loopIconArea.color = "#dfdfdf"
                    onExited: loopIconArea.color = "transparent"
                    onPressed: loopIconArea.color = "#cccccc"
                    onReleased: loopIconArea.color = "#dfdfdf"
                    onClicked: Player.cyclePlaybackMode()
                }
            }
        }
    }

    // 右下方设置区域
    Rectangle {
        id: rbControl
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: 140
        height: 109
        radius: 10
        color: "transparent"

        // 音量控制区域
        Rectangle {
            id: volumeControler
            width: 32
            height: 32
            radius: 4
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: -20
            anchors.verticalCenter: parent.verticalCenter
            color: "transparent"

            // 音量图标
            Rectangle {
                id: volumeIconRegion
                anchors.fill: parent
                width: 32
                height: parent.height
                radius: 4
                color: "#00000000"
                Image {
                    id: volumeImg
                    width: 32
                    height: 32
                    anchors.centerIn: parent
                    source: Player.volume > 0.6 ? "qrc:/img/img/Volume-High.svg"
                            : Player.volume > 0 ? "qrc:/img/img/Volume-Low.svg"
                            : "qrc:/img/img/Volume-Mute.svg"

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onEntered: {
                            volumeIconRegion.color = "#dfdfdf"
                            volArea.visible = true
                        }
                        onExited: {
                            if (volArea.focusing !== true
                                    && volumeSlider.hovered !== true) {
                                volArea.visible = false
                            }
                            volumeIconRegion.color = "transparent"
                        }
                        onPressed: volumeIconRegion.color = "#cccccc"
                        onReleased: volumeIconRegion.color = "#dfdfdf"
                        onClicked: {
                            Player.volume = Player.volume === 0 ? 0.3 : 0
                        }
                    }
                }
            }
        }

        // 音量条
        Rectangle {
            id: volArea
            anchors.horizontalCenter: volumeControler.horizontalCenter
            anchors.bottom: volumeControler.top
            height: 40
            width: 120
            color: "transparent"
            visible: false
            signal entered
            signal exited
            property bool focusing: false

            Image {
                id: volBg
                anchors.fill: parent
                source: "qrc:/img/img/message.png"

                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: {
                        volArea.entered()
                    }
                    onExited: {
                        volArea.exited()
                        //                        if (volumeSlider.hovered !== true) {
                        //                            volArea.visible = false
                        //                        }
                    }
                }
            }

            Slider {
                id: volumeSlider
                height: 4
                width: 100
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -5
                value: 0.7
                stepSize: 0.05
                hoverEnabled: true
                onMoved: Player.volume = value
                // 启动时同步恢复的音量（后续变化由下面的 Connections 同步）
                Component.onCompleted: value = Player.volume

                Connections {
                    target: Player
                    function onVolumeChanged() {
                        if (!volumeSlider.pressed)
                            volumeSlider.value = Player.volume
                    }
                }

                background: Rectangle {
                    width: parent.width
                    height: parent.height
                    color: "#f5f5f5"
                    radius: 2
                    Rectangle {
                        height: parent.height
                        width: volumeSlider.value * volumeSlider.width
                        implicitHeight: 4
                        implicitWidth: 100
                        radius: height / 2
                        color: "#ee938b"
                    }
                }

                handle: Rectangle {
                    id: volHandle
                    x: parent.visualPosition * (parent.width - implicitWidth)
                    anchors.verticalCenter: parent.verticalCenter
                    implicitWidth: 4
                    implicitHeight: 4
                    radius: 2
                    color: "transparent"
                }
            }

            onEntered: {
                focusing = true
            }
            onExited: {
                focusing = false
            }
        }

        // 播放列表按钮
        Rectangle {
            id: playListControl
            width: 32
            height: 32
            radius: 4
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.horizontalCenterOffset: 20
            anchors.verticalCenter: parent.verticalCenter
            color: "transparent"

            Image {
                id: playListIcon
                source: "qrc:/img/img/List.svg"
                anchors.fill: parent
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onEntered: playListControl.color = "#dfdfdf"
                    onExited: playListControl.color = "transparent"
                    onPressed: playListControl.color = "#cccccc"
                    onReleased: playListControl.color = "#dfdfdf"
                    onClicked: mainWindow.togglePlaylist()
                }
            }
        }
    }

    // 播放控制区域
    Rectangle {
        id: controlArea
        anchors.bottom: parent.bottom
        anchors.left: lbControl.right
        anchors.right: rbControl.left
        height: 109
        color: "transparent"

        // 上一首
        Rectangle {
            id: previousMusic
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            width: 50
            height: parent.height
            color: "transparent"

            Rectangle {
                id: peviousArea
                width: 30
                height: 30
                radius: 4
                anchors.centerIn: parent
                color: "transparent"

                Image {
                    id: previousIcon
                    anchors.fill: parent
                    source: "qrc:/img/img/Previous.svg"
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onEntered: peviousArea.color = "#dfdfdf"
                        onExited: peviousArea.color = "transparent"
                        onPressed: peviousArea.color = "#cccccc"
                        onReleased: peviousArea.color = "#dfdfdf"
                        onClicked: Player.previous()
                    }
                }
            }
        }

        // 播放
        Rectangle {
            id: playMusic
            anchors.bottom: parent.bottom
            anchors.left: previousMusic.right
            anchors.right: nextMusic.left
            height: parent.height
            color: "transparent"

            Rectangle {
                id: playBg1
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -3
                width: parent.width
                height: width
                radius: width / 2
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: "#dddddd"
                    }
                    GradientStop {
                        position: 0.7
                        color: "#f5f5f5"
                    }
                }

                Rectangle {
                    id: playBg2
                    anchors.centerIn: parent
                    anchors.verticalCenterOffset: 2
                    width: parent.width - 10
                    height: width
                    radius: width / 2
                    color: "#f5f5f5"
                    border.width: 1
                    border.color: "#dfdfdf"

                    Image {
                        id: playIcon
                        anchors.centerIn: parent
                        width: 30
                        height: 30
                        source: Player.playing ? "qrc:/img/img/Pause.svg" : "qrc:/img/img/Play.svg"

                        MouseArea {
                            anchors.fill: parent
                            hoverEnabled: true
                            onEntered: playBg2.color = "#dfdfdf"
                            onExited: playBg2.color = "#f5f5f5"
                            onPressed: playBg2.color = "#cccccc"
                            onReleased: playBg2.color = "#dfdfdf"

                            onClicked: Player.togglePlay()
                        }
                    }
                }
            }
        }

        // 下一首
        Rectangle {
            id: nextMusic
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            width: 50
            height: parent.height
            color: "transparent"

            Rectangle {
                id: nextArea
                width: 30
                height: 30
                radius: 4
                anchors.centerIn: parent
                color: "transparent"

                Image {
                    id: nextIcon
                    anchors.fill: parent
                    source: "qrc:/img/img/Next.svg"
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onEntered: nextArea.color = "#dfdfdf"
                        onExited: nextArea.color = "transparent"
                        onPressed: nextArea.color = "#cccccc"
                        onReleased: nextArea.color = "#dfdfdf"
                        onClicked: Player.next()
                    }
                }
            }
        }
    }

    // 左端时间
    Label {
        id: currentTime
        anchors.left: parent.left
        anchors.leftMargin: 3
        anchors.top: timeBar.bottom
        anchors.topMargin: 3
        color: "#aaaaaa"

        text: Player.positionText
        font.family: "Arial"
        font.pointSize: 9
    }
    // 右端时间
    Label {
        id: totalTime
        anchors.right: parent.right
        anchors.rightMargin: 3
        anchors.top: timeBar.bottom
        anchors.topMargin: 3
        color: "#aaaaaa"

        text: Player.durationText
        font.family: "Arial"
        font.pointSize: 9
    }

    TimeBar {
        id: timeBar
    }

    FileDialog {
        id: fileDialog
        fileMode: FileDialog.OpenFiles
        title: "选择音乐"
        currentFolder: musicUrl
        nameFilters: ["音乐文件 (*.mp3 *.wma *.flac *.ape)", "所有文件 (*)"]
        onAccepted: {
            Player.addFiles(selectedFiles)
        }
    }
}
