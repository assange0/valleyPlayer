cmake_minimum_required(VERSION 3.21)
project(valleyPlayer VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# 静态库 valleyPlayer_core 会被链进共享 QML plugin；共享对象要求所有输入
# （包括 Qt 为资源生成的 *_init.cpp 目标文件）都以 -fPIC 编译。全局打开最省心，
# 否则链接 plugin 时会报 "relocation R_X86_64_32S ... recompile with -fPIC"。
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# QuickEffects（QtQuick.Effects / MultiEffect）在部分发行版的 CMake 打包里只有
# QML 插件而没有 Qt6QuickEffectsConfig.cmake（本机 openSUSE Tumbleweed 即如此）。
# M2 的 CoverZone 已 `import QtQuick.Effects`，但 MultiEffect 是纯 QML 插件，
# 由 qt6-declarative-imports 在运行时提供，不需要 C++ 链接；能探测到
# Qt6::QuickEffects 目标时再链接，避免发行版差异把构建卡死。
find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core Gui Qml Quick QuickControls2 Multimedia Svg Widgets Test QuickTest)
find_package(Qt6 6.5 QUIET COMPONENTS QuickEffects)

# Widgets 不是 UI 技术选型：Qt.labs.platform 的 SystemTrayIcon / FileDialog 在
# 没有原生实现的平台会回退到 QtWidgets，官方要求此时使用 QApplication 并链接
# Qt6::Widgets。Qt6 高 DPI 常开，不再需要 AA_EnableHighDpiScaling。
qt_standard_project_setup(REQUIRES 6.5)

# QTP0004（Qt 6.8+）：qml/ 子目录里也有 .qml，模块需要为它生成额外的 qmldir。
# 采用新策略让 Qt 自动生成，而不是留下 CMake author warning 或退回旧行为。
if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

# ---------------------------------------------------------------------------
# QML 模块的 backing library
#
# core 保持 STATIC：M1 起 PlayerController / PlaylistModel 等业务状态都放这里，
# app、tst_core、qmltestrunner 可以复用同一份实现，而 QML 只做展示。
#
# qt_add_qml_module 会为 URI ValleyPlayer 生成 qmldir、*.qmltypes 和类型注册代码。
# 但“静态 backing + 默认静态 plugin”的 plugin 是 .a，只能被链接进 app；像
# qmltestrunner 这样的外部进程无法 dlopen 静态库，测试就会报
# "module ValleyPlayer plugin not found"。
#
# 所以这里预建一个 SHARED plugin 并通过 PLUGIN_TARGET 交给 qt_add_qml_module：
# build 树里会得到 ValleyPlayer/qmldir 与 ValleyPlayer/libvalleyPlayer_coreplugin.so，
# qmltestrunner -import build 和 engine.addImportPath(build) 都能按 URI 找到模块。
# （PLUGIN_TARGET 已存在时 Qt 不会改写它的 STATIC/SHARED 类型。）
#
# OUTPUT_DIRECTORY 必须落在 build/ValleyPlayer（URI 对应的目录）而不是 build 根：
# QML 的 import 查找规则是 <import-path>/<URI>/qmldir，-import build 才找得到。
# ---------------------------------------------------------------------------
qt_add_library(valleyPlayer_core STATIC)
target_sources(valleyPlayer_core PRIVATE
    src/appinfo.cpp
    src/appinfo.h
    src/coverprovider.cpp
    src/coverprovider.h
    src/looppolicy.cpp
    src/looppolicy.h
    src/nameparser.cpp
    src/nameparser.h
    src/playlistmodel.cpp
    src/playlistmodel.h
    src/playlistfiltermodel.cpp
    src/playlistfiltermodel.h
    src/playercontroller.cpp
    src/playercontroller.h
)
# core 的 C++ 对象（PlayerController）依赖 Qt Multimedia；PUBLIC 使静态库的
# 使用方（app、coreplugin、tst_core/tst_integration）一并获得链接依赖。
target_link_libraries(valleyPlayer_core PUBLIC Qt6::Multimedia Qt6::Quick)
# qmltyperegistrar 生成的文件用 #include <appinfo.h> 找 QML_ELEMENT 类型；
# 把 src 加进 include path，类型注册代码才能编译。
target_include_directories(valleyPlayer_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
add_library(valleyPlayer_coreplugin SHARED)

# Theme.qml 用 pragma Singleton 声明单例；Qt 6.12 生成 qmldir 时读取的是
# 源文件属性 QT_QML_SINGLETON_TYPE（仅写 pragma 不会在 qmldir 里加 singleton
# 关键字，运行时 Theme.xxx 会变成 undefined）。两者都要，缺一不可。
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(valleyPlayer_core
    URI ValleyPlayer
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/IconButton.qml
        qml/TitleBar.qml
        qml/NowPlaying.qml
        qml/ProgressBar.qml
        qml/VolumeControl.qml
        qml/TransportBar.qml
        qml/CoverZone.qml
        qml/EmptyState.qml
        qml/PlaylistPanel.qml
        qml/TrackRow.qml
        qml/ConfirmDialog.qml
        qml/Toast.qml
    RESOURCES
        icons/app.svg
        icons/window-min.svg
        icons/window-close.svg
        icons/play.svg
        icons/pause.svg
        icons/previous.svg
        icons/next.svg
        icons/repeat.svg
        icons/repeat-one.svg
        icons/shuffle.svg
        icons/sequential.svg
        icons/volume-high.svg
        icons/volume-low.svg
        icons/volume-mute.svg
        icons/folder-add.svg
        icons/heart.svg
        icons/heart-filled.svg
        icons/minus.svg
        icons/list.svg
        icons/chevron-up.svg
        icons/search.svg
        icons/trash.svg
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/ValleyPlayer
    PLUGIN_TARGET valleyPlayer_coreplugin
)

# ---------------------------------------------------------------------------
# 可执行程序
# ---------------------------------------------------------------------------
qt_add_executable(valleyPlayer
    src/main.cpp
)

target_link_libraries(valleyPlayer PRIVATE
    valleyPlayer_core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Multimedia
    Qt6::Svg
    Qt6::Widgets
)

# app 自己没有 QML 文件；QML 类型与资源都在 valleyPlayer_core 的模块 plugin 里。
# 发行版 Qt 是 shared 构建，qmlimportscanner 会尝试为 Qt 自带的 QML 插件寻找
# 静态 link target（qtquick2plugin 等），但那些目标不在 scope，逐条刷 warning；
# 关掉 app 的 import scan，运行时仍由共享 plugin 正常注册类型。
set_target_properties(valleyPlayer PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)

# QuickEffects 只在发行版提供 CMake 目标时链接；M2 的 MultiEffect 走 QML 插件，
# 没有该 CMake 目标也不影响构建与运行。
if(TARGET Qt6::QuickEffects)
    target_link_libraries(valleyPlayer PRIVATE Qt6::QuickEffects)
endif()


# ---------------------------------------------------------------------------
# L4 截图工具：offscreen 渲染 Main，产出 build/screenshots/{mini,expanded,empty,error}.png
# 不是 ctest；由 scripts/grab-screenshots.sh 调用，供 lead 做视觉验收。
# ---------------------------------------------------------------------------
qt_add_executable(grab_screenshots
    tools/screenshot_tool.cpp
)
target_link_libraries(grab_screenshots PRIVATE
    valleyPlayer_core
    Qt6::Quick
    Qt6::Gui
)
set_target_properties(grab_screenshots PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)

# ---------------------------------------------------------------------------
# 测试
#
# L2 QML 组件测试。ctest 用 Qt 自带的 qmltestrunner，加载 build 树的
# ValleyPlayer 模块；offscreen 保证 CI/无桌面环境不弹真实窗口。
# ---------------------------------------------------------------------------
enable_testing()

add_test(NAME tst_qml
    COMMAND $<TARGET_FILE:Qt6::qmltestrunner>
        -import ${CMAKE_BINARY_DIR}
        -input ${CMAKE_CURRENT_SOURCE_DIR}/tests/qml
)
set_tests_properties(tst_qml PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/test-config;XDG_DATA_HOME=${CMAKE_BINARY_DIR}/test-data;XDG_CACHE_HOME=${CMAKE_BINARY_DIR}/test-cache"
)

# L1：纯 C++ 单元测试（不建 QML 引擎）。
qt_add_executable(tst_core
    tests/tst_core.cpp
)
target_link_libraries(tst_core PRIVATE
    valleyPlayer_core
    Qt6::Test
)
set_target_properties(tst_core PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
add_test(NAME tst_core COMMAND $<TARGET_FILE:tst_core>)
set_tests_properties(tst_core PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# L3：真实文件 + QMediaPlayer 集成测试（自定义 main 使用 QGuiApplication）。
qt_add_executable(tst_integration
    tests/tst_integration.cpp
)
target_link_libraries(tst_integration PRIVATE
    valleyPlayer_core
    Qt6::Multimedia
    Qt6::Gui
    Qt6::Test
)
set_target_properties(tst_integration PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
add_test(NAME tst_integration COMMAND $<TARGET_FILE:tst_integration>)
set_tests_properties(tst_integration PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)