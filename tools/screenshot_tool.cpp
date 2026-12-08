#include <QApplication>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QSettings>
#include <QSize>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>

#include "playercontroller.h"

namespace {

QString writeSilentWav(const QString &dir, const QString &name)
{
    const QString path = QDir(dir).filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};

    const quint32 sampleRate = 8000;
    const quint16 channels = 1;
    const quint16 bits = 16;
    const quint32 dataSize = sampleRate / 5 * channels * (bits / 8);
    const quint32 byteRate = sampleRate * channels * (bits / 8);
    const quint16 blockAlign = channels * (bits / 8);

    QDataStream out(&file);
    out.setByteOrder(QDataStream::LittleEndian);
    file.write("RIFF");
    out << quint32(36 + dataSize);
    file.write("WAVEfmt ");
    out << quint32(16) << quint16(1) << channels << sampleRate
        << byteRate << blockAlign << bits;
    file.write("data");
    out << dataSize;
    file.write(QByteArray(int(dataSize), '\0'));
    file.close();
    return path;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayer"));
    QCoreApplication::setApplicationName(QStringLiteral("valleyPlayer"));

    QTemporaryDir tempDir;
    QStringList arguments = QCoreApplication::arguments();
    const bool useUserConfig = arguments.removeAll(QStringLiteral("--user-config")) > 0;

    QSize requestedSize;
    const int sizeIndex = arguments.indexOf(QStringLiteral("--size"));
    if (sizeIndex >= 0 && sizeIndex + 1 < arguments.size()) {
        const QStringList parts = arguments.at(sizeIndex + 1).split(QLatin1Char('x'));
        if (parts.size() == 2)
            requestedSize = QSize(parts.at(0).toInt(), parts.at(1).toInt());
        arguments.removeAt(sizeIndex + 1);
        arguments.removeAt(sizeIndex);
    }

    if (useUserConfig) {
        // 复制现有配置到临时目录，既能截到真实封面/歌单，又不会改用户配置。
        QSettings source;
        const QString sourceFile = source.fileName();
        const QString configDir = QDir(tempDir.path()).filePath(QStringLiteral("ValleyPlayer"));
        QDir().mkpath(configDir);
        const QString dest = QDir(configDir).filePath(QStringLiteral("valleyPlayer.conf"));
        const bool copied = QFile::copy(sourceFile, dest);
        if (!copied)
            fprintf(stderr, "Failed to copy config %s to %s\n",
                    qPrintable(sourceFile), qPrintable(dest));
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tempDir.path());
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, tempDir.path());
    } else {
        QStandardPaths::setTestModeEnabled(true);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, tempDir.path());
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, tempDir.path());
    }

    QQmlApplicationEngine engine;
    engine.loadFromModule("ValleyPlayer", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    if (!window)
        return 1;
    window->setProperty("trayEnabled", false);
    if (requestedSize.isValid())
        window->resize(requestedSize);

    auto *player = PlayerController::instance();
    if (!useUserConfig) {
        player->setVolume(0.0f);
        player->setMuted(true);
        player->addFiles({
            QUrl::fromLocalFile(writeSilentWav(tempDir.path(), QStringLiteral("01 Silent Track.wav"))),
            QUrl::fromLocalFile(writeSilentWav(tempDir.path(), QStringLiteral("02 Another Track.wav")))
        });
    }

    const QString outputDir = arguments.value(1, QStringLiteral("docs"));
    const QString coverPath = QDir(outputDir).filePath(QStringLiteral("screenshot-cover.png"));
    const QString playlistPath = QDir(outputDir).filePath(QStringLiteral("screenshot-playlist.png"));

    QTimer::singleShot(1200, [window, coverPath, playlistPath]() {
        window->grabWindow().save(coverPath);
        window->setProperty("playlistOpen", true);
        QTimer::singleShot(600, [window, playlistPath]() {
            window->grabWindow().save(playlistPath);
            QCoreApplication::quit();
        });
    });

    return app.exec();
}