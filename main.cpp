#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QLockFile>
#include <QMessageBox>
#include <QQmlApplicationEngine>
#include <QStandardPaths>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);          // Qt.labs.platform 托盘需要 QApplication
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayer"));
    QCoreApplication::setApplicationName(QStringLiteral("valleyPlayer"));
    QCoreApplication::setApplicationVersion(QStringLiteral("2.1"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Valley Player"));

    // 两个实例会同时写同一份 QSettings，最后一个退出者会覆盖歌单。
    QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtimeDir.isEmpty())
        runtimeDir = QDir::tempPath();
    QLockFile lockFile(QDir(runtimeDir).filePath(QStringLiteral("valleyPlayer.lock")));
    lockFile.setStaleLockTime(30000);
    if (!lockFile.tryLock(100)) {
        QMessageBox::information(nullptr, QCoreApplication::applicationName(),
                                 QCoreApplication::translate(
                                     "main", "valleyPlayer 已经在运行。"));
        return 0;
    }

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() {
                         qCritical() << "Failed to create the QML root object";
                         QCoreApplication::exit(-1);
                     },
                     Qt::QueuedConnection);

    engine.loadFromModule("ValleyPlayer", "Main");
    return app.exec();
}