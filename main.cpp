#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);          // 托盘图标需要 QApplication（Widgets）

    // QSettings 持久化落到 ~/.config/ValleyPlayer/valleyPlayer.conf（与旧 Qt5 版同一文件）
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayer"));
    QCoreApplication::setApplicationName(QStringLiteral("valleyPlayer"));

    QQmlApplicationEngine engine;
    const QStringList musicPaths = QStandardPaths::standardLocations(QStandardPaths::MusicLocation);
    const QUrl musicUrl = QUrl::fromLocalFile(musicPaths.isEmpty() ? QDir::homePath() : musicPaths.first());
    engine.rootContext()->setContextProperty(QStringLiteral("musicUrl"), musicUrl);

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);

    engine.loadFromModule("ValleyPlayer", "Main");
    return app.exec();
}
