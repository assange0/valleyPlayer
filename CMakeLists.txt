cmake_minimum_required(VERSION 3.21)
project(valleyPlayer VERSION 2.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 测试入口 scripts/headless.sh 是 POSIX shell；Windows 默认只构建应用。
if(WIN32)
    set(_valley_tests_default OFF)
else()
    set(_valley_tests_default ON)
endif()
option(VALLEYPLAYER_BUILD_TESTS "Build unit/integration/QML tests" ${_valley_tests_default})

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core Gui Qml Quick QuickControls2 Multimedia Widgets)

if(VALLEYPLAYER_BUILD_TESTS)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Test QuickTest)
endif()

qt_standard_project_setup(REQUIRES 6.8)

if(MSVC)
    # 源文件（main.cpp、tests 等）含中文注释/字符串，统一按 UTF-8 编译。
    add_compile_options(/utf-8)
endif()

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

# ---------------------------------------------------------------------------
# core：C++ 逻辑 + QML 模块。做成静态库，让 app / tst_core / 集成测试复用。
# ---------------------------------------------------------------------------
qt_add_library(valleyPlayer_core STATIC)
target_sources(valleyPlayer_core PRIVATE
    src/coverprovider.cpp
    src/coverprovider.h
    src/looppolicy.cpp
    src/looppolicy.h
    src/nameparser.cpp
    src/nameparser.h
    src/playercontroller.cpp
    src/playercontroller.h
    src/playlistmodel.cpp
    src/playlistmodel.h
    src/settingsstore.cpp
    src/settingsstore.h
    img.qrc
)
target_link_libraries(valleyPlayer_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::Multimedia
)
target_include_directories(valleyPlayer_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(MSVC)
    # MSVC 不认 -Wall/-Wextra/-Wpedantic；/utf-8 已在全局设置。
    target_compile_options(valleyPlayer_core PRIVATE /W4)
else()
    target_compile_options(valleyPlayer_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Theme.qml 是 pragma Singleton；Qt 6 生成 qmldir 还需要这个源文件属性。
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# QML 测试需要能从外部进程 import 模块，所以给 qt_add_qml_module 一个共享
# plugin target；app 和测试共用同一份类型/资源。
add_library(valleyPlayer_coreplugin SHARED)

qt_add_qml_module(valleyPlayer_core
    URI ValleyPlayer
    VERSION 1.0
    QML_FILES
        Main.qml
        PlayListView.qml
        PlaylistRow.qml
        Theme.qml
        ConfirmDialog.qml
        Toast.qml
        common/ControlBar.qml
        common/IconButton.qml
        common/TimeBar.qml
        common/TitleBar.qml
        common/TopBar.qml
        common/TransportBar.qml
        common/VolumeControl.qml
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/ValleyPlayer
    PLUGIN_TARGET valleyPlayer_coreplugin
)

# Qt 6 在 :/qt/qml/ 下找 qtquickcontrols2.conf。
qt_add_resources(valleyPlayer_core "controls_conf"
    PREFIX "/qt/qml"
    FILES qtquickcontrols2.conf
)

# ---------------------------------------------------------------------------
# 可执行程序
# ---------------------------------------------------------------------------
qt_add_executable(valleyPlayer main.cpp)
target_link_libraries(valleyPlayer PRIVATE
    valleyPlayer_core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Multimedia
    Qt6::Widgets
)
# 这里不能再设 QT_QML_MODULE_NO_IMPORT_SCAN：qt_generate_deploy_qml_app_script()
# 生成的部署脚本在 install 阶段要读可执行文件的 QML import 扫描结果
# （.qt/deploy_qml_imports/valleyPlayer.cmake），关掉扫描会直接报
# "No QML imports information recorded for target valleyPlayer"。
set_target_properties(valleyPlayer PROPERTIES
    WIN32_EXECUTABLE TRUE
)


# 文档截图工具：在 Xvfb+xcb 下渲染完整 shader 效果，不抓宿主屏幕。
qt_add_executable(screenshot_tool tools/screenshot_tool.cpp)
target_link_libraries(screenshot_tool PRIVATE valleyPlayer_core Qt6::Quick Qt6::Gui Qt6::Widgets)
set_target_properties(screenshot_tool PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)

# ---------------------------------------------------------------------------
# 安装与部署
# ---------------------------------------------------------------------------
# 部署脚本按 CMake 默认安装布局（GNUInstallDirs）摆放：可执行文件和 qt.conf 在
# bin/，Qt 库在 ${CMAKE_INSTALL_LIBDIR}，Qt 插件和 QML 模块的目录取自 Qt 自身的
# 安装布局（官方 Qt 是 plugins/ 与 qml/）。可执行文件必须装到
# ${CMAKE_INSTALL_BINDIR}，否则读不到同目录的 qt.conf。
# Qt 运行时、Qt 插件和 QML 模块（含 ValleyPlayer 的 qmldir 与插件）都由
# qt_generate_deploy_qml_app_script() 生成的脚本在 install 阶段补齐，
# 不需要再手工调用 windeployqt，也不要再单独安装 valleyPlayer_coreplugin。
install(TARGETS valleyPlayer
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
qt_generate_deploy_qml_app_script(
    TARGET valleyPlayer
    OUTPUT_SCRIPT deploy_script
    # 平台/静态 Qt 不支持部署运行时依赖时不要直接报错，只部署项目自己的 QML 模块。
    NO_UNSUPPORTED_PLATFORM_ERROR
    DEPLOY_USER_QML_MODULES_ON_UNSUPPORTED_PLATFORM
)
install(SCRIPT ${deploy_script})
install(FILES README.md LICENSE DESTINATION .)

# ---------------------------------------------------------------------------
# 测试
# ---------------------------------------------------------------------------
if(VALLEYPLAYER_BUILD_TESTS)
    enable_testing()

    add_executable(tst_core tests/tst_core.cpp)
    target_link_libraries(tst_core PRIVATE valleyPlayer_core Qt6::Test)
    set_target_properties(tst_core PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
    add_test(NAME tst_core
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/headless.sh $<TARGET_FILE:tst_core>)

    add_executable(tst_state tests/tst_state.cpp)
    target_link_libraries(tst_state PRIVATE valleyPlayer_core Qt6::Test Qt6::Gui)
    set_target_properties(tst_state PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
    add_test(NAME tst_state
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/headless.sh $<TARGET_FILE:tst_state>)

    add_executable(tst_integration tests/tst_integration.cpp)
    target_link_libraries(tst_integration PRIVATE valleyPlayer_core Qt6::Test Qt6::Gui)
    set_target_properties(tst_integration PROPERTIES QT_QML_MODULE_NO_IMPORT_SCAN TRUE)
    add_test(NAME tst_integration
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/headless.sh $<TARGET_FILE:tst_integration>)

    add_test(NAME tst_qml
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/headless.sh
            $<TARGET_FILE:Qt6::qmltestrunner>
            -import ${CMAKE_BINARY_DIR}
            -input ${CMAKE_CURRENT_SOURCE_DIR}/tests/qml
    )
    set_tests_properties(tst_qml PROPERTIES
        ENVIRONMENT "XDG_CONFIG_HOME=${CMAKE_BINARY_DIR}/test-config;XDG_DATA_HOME=${CMAKE_BINARY_DIR}/test-data;XDG_CACHE_HOME=${CMAKE_BINARY_DIR}/test-cache"
    )

    add_custom_target(qmllint
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/scripts/lint-qml.sh ${CMAKE_BINARY_DIR}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Running qmllint on the QML sources"
        VERBATIM
    )
endif()