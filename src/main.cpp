#include "playercontroller.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>
#include <QQmlApplicationEngine>
#include <QStringList>
#include <QUrl>

int main(int argc, char *argv[])
{
    // 用 QApplication 而不是 QGuiApplication：Qt.labs.platform 的托盘/原生文件
    // 对话框在没有原生实现的平台会回退到 QtWidgets，官方要求此时必须是
    // QApplication（M2 接托盘/原生文件对话框前先把基类定对）。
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

    // 可测试性入口：命令行位置参数就是“自动加歌 + 播放第一首新增曲”。
    // 集成测试与日常拖命令行走同一条路径，不另设测试后门。
    PlayerController *controller = PlayerController::instance();

    static const QStringList audioSuffixes = {
        QStringLiteral("mp3"), QStringLiteral("flac"), QStringLiteral("wav"),
        QStringLiteral("ogg"), QStringLiteral("ape"), QStringLiteral("wma"),
        QStringLiteral("m4a"),
    };

    QList<QUrl> files;
    for (int i = 1; i < argc; ++i) {
        const QString path = QString::fromLocal8Bit(argv[i]);
        const QFileInfo info(path);
        if (!info.exists() || !info.isFile()) {
            qWarning() << "Ignoring non-file argument:" << path;
            continue;
        }
        if (!audioSuffixes.contains(info.suffix().toLower())) {
            qWarning() << "Ignoring unsupported audio extension:" << path;
            continue;
        }
        files.append(QUrl::fromLocalFile(info.absoluteFilePath()));
    }

    if (!files.isEmpty()) {
        const int firstAdded = controller->playlist()->addUrls(files);
        if (firstAdded >= 0)
            controller->playIndex(firstAdded);
    } else if (controller->playlist()->count() > 0) {
        // 无参数启动：恢复歌单与上次 currentIndex，但停在暂停态，不自动出声。
        controller->restorePausedTrack();
    }

    return app.exec();
}