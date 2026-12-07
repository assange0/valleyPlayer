cmake_minimum_required(VERSION 3.21)
project(valleyPlayer VERSION 1.0 LANGUAGES CXX)

# 继续用 img.qrc，保证 QML 里 qrc:/img/img/xxx.png 全部不用改
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Multimedia Widgets)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(valleyPlayer
    main.cpp
    img.qrc
)

qt_add_qml_module(valleyPlayer
    URI ValleyPlayer
    VERSION 1.0
    QML_FILES
        Main.qml
        PlayListView.qml
        common/ControlBar.qml
        common/TimeBar.qml
        common/TitleBar.qml
        common/TopBar.qml
    SOURCES
        src/playlistmodel.h
        src/playlistmodel.cpp
        src/playercontroller.h
        src/playercontroller.cpp
)

target_include_directories(valleyPlayer PRIVATE src)

target_link_libraries(valleyPlayer PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Multimedia
    Qt6::Widgets        # QApplication + Qt.labs.platform 托盘图标需要
)

# Qt6 在 :/qt/qml/ 下找 qtquickcontrols2.conf（原来是 :/qtquickcontrols2.conf，实际没生效）
qt_add_resources(valleyPlayer "controls_conf"
    PREFIX "/qt/qml"
    FILES qtquickcontrols2.conf
)
