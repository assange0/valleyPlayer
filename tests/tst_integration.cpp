#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "playercontroller.h"

/*
 * 集成测试：真实 QMediaPlayer + 一个损坏文件和有效 WAV。
 * 目标不是测声音，而是锁住“坏文件不删除、标记、跳过”的行为。
 * 没有可用的多媒体后端/音频设备时明确 QSKIP。
 */
class TestIntegration : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanupTestCase();

    void badFileIsMarkedAndSkippedNotRemoved();
    void missingFileIsKeptAndSkipped();
    void allBadFilesStopWithoutDeleting();
    void clearResetsCurrentTrack();

private:
    QString writeBadFile(const QString &name = QStringLiteral("bad.mp3"));
    QString writeSilentWav();

    QTemporaryDir m_dir;
};

void TestIntegration::initTestCase()
{
    QVERIFY(m_dir.isValid());
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayerTests"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_integration"));
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_dir.path());

    QSettings settings;
    settings.clear();
    settings.sync();

    // 没有音频服务器时不要假装测试通过，也不要让 CI 因环境失败。
    const QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    const bool hasAudioServer = QFileInfo::exists(runtimeDir + QStringLiteral("/pipewire-0"))
        || QFileInfo::exists(runtimeDir + QStringLiteral("/pulse/native"));
    if (!hasAudioServer)
        QSKIP("PipeWire/PulseAudio socket not available; integration tests skipped");
}

void TestIntegration::init()
{
    PlayerController *player = PlayerController::instance();
    player->stop();
    player->clearPlaylist();
    player->setPlaybackMode(PlayerController::Sequential);
    player->setVolume(0.0f);
    player->setMuted(true);
}

void TestIntegration::cleanupTestCase()
{
    PlayerController *player = PlayerController::instance();
    player->stop();
    player->clearPlaylist();

    QSettings settings;
    settings.clear();
    settings.sync();
}

QString TestIntegration::writeBadFile(const QString &name)
{
    const QString path = QDir(m_dir.path()).filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write("this is definitely not an mp3 frame");
    file.close();
    return path;
}

QString TestIntegration::writeSilentWav()
{
    // 0.2 秒、8kHz、单声道、16-bit PCM 的静音 WAV。
    const QString path = QDir(m_dir.path()).filePath(QStringLiteral("silent.wav"));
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

void TestIntegration::badFileIsMarkedAndSkippedNotRemoved()
{
    PlayerController *player = PlayerController::instance();
    const QString bad = writeBadFile();
    const QString good = writeSilentWav();
    QVERIFY(!bad.isEmpty() && !good.isEmpty());

    player->addFiles({QUrl::fromLocalFile(bad), QUrl::fromLocalFile(good)});
    QCOMPARE(player->playlist()->count(), 2);

    player->playAt(0);

    // 坏文件必须保留在列表里，并被标记为 Unplayable；随后尝试下一首。
    QTRY_VERIFY_WITH_TIMEOUT(
        player->playlist()->availabilityAt(0) == PlaylistModel::Unplayable, 8000);
    QCOMPARE(player->playlist()->count(), 2);
    QTRY_VERIFY_WITH_TIMEOUT(player->currentIndex() == 1, 8000);
}

void TestIntegration::missingFileIsKeptAndSkipped()
{
    PlayerController *player = PlayerController::instance();
    const QString good = writeSilentWav();
    const QString missing = QDir(m_dir.path()).filePath(QStringLiteral("gone.mp3"));
    QVERIFY(!good.isEmpty());

    player->addFiles({QUrl::fromLocalFile(missing), QUrl::fromLocalFile(good)});
    QCOMPARE(player->playlist()->count(), 2);
    QCOMPARE(player->playlist()->availabilityAt(0), PlaylistModel::Missing);

    player->playAt(0);
    QTRY_VERIFY_WITH_TIMEOUT(player->currentIndex() == 1, 5000);
    QCOMPARE(player->playlist()->count(), 2);
}

void TestIntegration::allBadFilesStopWithoutDeleting()
{
    PlayerController *player = PlayerController::instance();
    const QString bad1 = writeBadFile(QStringLiteral("bad1.mp3"));
    const QString bad2 = writeBadFile(QStringLiteral("bad2.mp3"));
    QVERIFY(!bad1.isEmpty() && !bad2.isEmpty());

    player->clearPlaylist();
    player->addFiles({QUrl::fromLocalFile(bad1), QUrl::fromLocalFile(bad2)});
    QCOMPARE(player->playlist()->count(), 2);

    player->playAt(0);
    QTRY_VERIFY_WITH_TIMEOUT(
        player->playlist()->availabilityAt(0) == PlaylistModel::Unplayable
            && player->playlist()->availabilityAt(1) == PlaylistModel::Unplayable,
        10000);
    QTRY_VERIFY_WITH_TIMEOUT(!player->isPlaying(), 5000);
    QCOMPARE(player->playlist()->count(), 2);
}

void TestIntegration::clearResetsCurrentTrack()
{
    PlayerController *player = PlayerController::instance();
    const QString good = writeSilentWav();
    QVERIFY(!good.isEmpty());

    player->addFiles({QUrl::fromLocalFile(good)});
    player->playAt(0);
    QTRY_VERIFY_WITH_TIMEOUT(player->currentIndex() == 0, 5000);

    player->clearPlaylist();
    QCOMPARE(player->currentIndex(), -1);
    QCOMPARE(player->playlist()->count(), 0);
    QCOMPARE(player->title(), QString());
    QCOMPARE(player->coverSource(), QString());
}

QTEST_MAIN(TestIntegration)

#include "tst_integration.moc"