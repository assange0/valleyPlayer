#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    // 用 QApplication 而不是 QGuiApplication：Qt.labs.platform 的托盘/原生文件
    // 对话框在没有原生实现的平台会回退到 QtWidgets，官方要求此时必须是
    // QApplication（即使 M0 还只有窗口，M2 接托盘前先把基类定对）。
    QApplication app(argc, argv);

    // QSettings（M1 音量/循环模式）和 QStandardPaths 都依赖这两个身份；
    // 组织名/应用名必须与应用发布时保持一致，否则升级后读不到旧配置。
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayer"));
    QCoreApplication::setApplicationName(QStringLiteral("valleyPlayer"));
    QCoreApplication::setApplicationVersion(QStringLiteral("2.0"));

    QQmlApplicationEngine engine;

    // 开发期直接从 build 树加载 QML 模块：valleyPlayer_core 是静态 backing，
    // 它的 qmldir/plugin 位于 build/ValleyPlayer（见 CMakeLists 注释）。
    // 把可执行文件目录加入 import path 后，engine 能按 URI 找到该模块；
    // 发布时只需把 ValleyPlayer 目录放到可执行文件旁边即可沿用这条路径。
    engine.addImportPath(QCoreApplication::applicationDirPath());

    // Qt6 推荐用 loadFromModule 代替 qrc:/main.qml；模块由 qt_add_qml_module
    // 以资源形式编进 valleyPlayer_core。
    engine.loadFromModule("ValleyPlayer", "Main");
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "Failed to load QML module ValleyPlayer/Main";
        return -1;
    }

    // M1 再解析命令行位置参数（音频文件/目录）并加入歌单；M0 保持纯骨架。
    // 集成测试也会复用这个入口，避免测试专用后门。
    return app.exec();
}