#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "playercontroller.h"

/*
 * L3 集成测试：真实文件 + 真实 QMediaPlayer，不走 QML 引擎。
 *
 * 通过 PlayerController::instance() 直接驱动，验证 argv 入口背后的同一条
 * C++ 路径：加歌 → playIndex → position 推进 → EndOfMedia 切歌 → 坏文件
 * 自动跳歌 → QSettings 持久化。环境不可达时按 §10.10 QSKIP 转手动验收。
 */
class TestIntegration : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanupTestCase();

    void test_playbackFormats_data();
    void test_playbackFormats();
    void test_endOfMediaRepeatList();
    void test_badFileAdvances();
    void test_threeBadFilesStop();
    void test_removeCurrentAdjustsSelection();
    void test_restorePausedTrack();
    void test_settingsRoundTrip();

private:
    QString badMp3Path(const QString &name);

    QTemporaryDir m_tempDir;
    PlayerController *m_controller = nullptr;

    const QStringList m_audioFiles = {
        QStringLiteral("/home/roger/Music/01 完美的一天.flac"),
        QStringLiteral("/home/roger/Music/安琴 - 传奇.mp3"),
        QStringLiteral("/home/roger/Music/林志炫 - 你的样子.wav"),
        QStringLiteral("/home/roger/Music/王菲-我也不想这样.ape"),
    };
};

void TestIntegration::initTestCase()
{
    QVERIFY(m_tempDir.isValid());

    // 测试隔离：QStandardPaths 测试模式 + QSettings 指向临时目录。
    QStandardPaths::setTestModeEnabled(true);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_tempDir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_tempDir.path());
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayerTests"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_integration"));

    QSettings settings;
    settings.clear();
    settings.sync();
    QFile::remove(PlaylistModel::storageFilePath());

    // PipeWire / PulseAudio 都不可用时不能假装测试通过；明确 QSKIP，
    // 报告里转人工播放验收。
    const QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    const QString pipewireSocket = runtimeDir + QStringLiteral("/pipewire-0");
    const QString pulseSocket = runtimeDir + QStringLiteral("/pulse/native");
    if (!QFileInfo::exists(pipewireSocket) && !QFileInfo::exists(pulseSocket)) {
        QSKIP("PipeWire/PulseAudio socket not available; playback integration test skipped "
              "(manual acceptance required).");
    }

    for (const QString &path : m_audioFiles) {
        if (!QFileInfo::exists(path))
            QSKIP(qPrintable(QStringLiteral("Required test audio missing: %1").arg(path)));
    }

    m_controller = PlayerController::instance();
}

void TestIntegration::init()
{
    QVERIFY(m_controller != nullptr);
    m_controller->stop();
    m_controller->playlist()->clear();
    m_controller->setLoopMode(PlayerController::Sequential);
    m_controller->setVolume(0.7);
    // 自动化测试不应该在用户机器上真的出声；QAudioOutput muted 不影响
    // QMediaPlayer 解码与 position 推进。
    m_controller->setMuted(true);
}

void TestIntegration::cleanupTestCase()
{
    if (m_controller) {
        m_controller->stop();
        m_controller->playlist()->clear();
    }
    QFile::remove(PlaylistModel::storageFilePath());

    QSettings settings;
    settings.clear();
    settings.sync();
}

QString TestIntegration::badMp3Path(const QString &name)
{
    const QString path = QDir(m_tempDir.path()).filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write("this is definitely not an mp3 frame");
    file.close();
    return path;
}

void TestIntegration::test_playbackFormats_data()
{
    QTest::addColumn<QString>("path");
    QTest::newRow("flac") << m_audioFiles.at(0);
    QTest::newRow("mp3") << m_audioFiles.at(1);
    QTest::newRow("wav") << m_audioFiles.at(2);
    QTest::newRow("ape") << m_audioFiles.at(3);
}

void TestIntegration::test_playbackFormats()
{
    // 4 种真实格式逐个验证：能进入 playing、position 真的推进、duration > 0。
    // 首次初始化 PipeWire/FFmpeg 可能明显慢于 1.5s，给足 20s 上限；实际
    // position 一旦推进就结束等待，不会固定 sleep。
    QFETCH(QString, path);

    m_controller->playlist()->clear();
    const int index = m_controller->playlist()->addUrls({QUrl::fromLocalFile(path)});
    QCOMPARE(index, 0);
    m_controller->playIndex(0);
    QVERIFY2(m_controller->loading(), "loading must be true immediately after playIndex");

    QTRY_VERIFY_WITH_TIMEOUT(m_controller->playing(), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->duration() > 0, 5000);
    // 实测 flac/mp3/wav 首帧 100-150ms；ape 首次打开时 FFmpeg 需要建索引，
    // 本机约 12s，因此 position 上限给 20s（playing/duration 仍 5s）。
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->position() > 0, 20000);
    QVERIFY2(m_controller->errorString().isEmpty(),
             qPrintable(QStringLiteral("Unexpected playback error for %1: %2")
                            .arg(path, m_controller->errorString())));
    QTRY_VERIFY_WITH_TIMEOUT(!m_controller->loading(), 5000);

    // 安琴 - 传奇.mp3 带内嵌 PNG 封面；验证 M2 的 coverImage/hasCover。
    if (path.endsWith(QStringLiteral(".mp3"))) {
        QTRY_VERIFY_WITH_TIMEOUT(m_controller->hasCover(), 5000);
        QVERIFY(!m_controller->coverImage().isNull());
        QVERIFY(m_controller->coverImage().width() > 0);
    }

    m_controller->stop();
}

void TestIntegration::test_endOfMediaRepeatList()
{
    m_controller->playlist()->clear();
    QCOMPARE(m_controller->playlist()->addUrls(
                 {QUrl::fromLocalFile(m_audioFiles.at(0)), QUrl::fromLocalFile(m_audioFiles.at(1))}),
             0);
    m_controller->setLoopMode(PlayerController::RepeatList);
    m_controller->playIndex(0);

    QTRY_VERIFY_WITH_TIMEOUT(m_controller->duration() > 0, 5000);
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->seekable(), 5000);

    // 跳到结尾前 500ms，让 QMediaPlayer 自己发 EndOfMedia；RepeatList 应
    // 自动切到 index 1 并继续播放，而不是停住。
    m_controller->seek(m_controller->duration() - 500);
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->currentIndex() == 1, 8000);
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->playing(), 5000);
    QCOMPARE(m_controller->errorString(), QString());
}

void TestIntegration::test_badFileAdvances()
{
    const QString bad = badMp3Path(QStringLiteral("bad.mp3"));
    QVERIFY(!bad.isEmpty());
    const QString good = m_audioFiles.at(1);

    m_controller->playlist()->clear();
    QCOMPARE(m_controller->playlist()->addUrls(
                 {QUrl::fromLocalFile(bad), QUrl::fromLocalFile(good)}),
             0);
    m_controller->setLoopMode(PlayerController::RepeatList);
    m_controller->playIndex(0);

    // 坏文件应记录 errorString 并自动跳到 index 1；不得卡在坏文件死循环。
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->currentIndex() == 1, 8000);
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->playing(), 5000);
    QVERIFY(!m_controller->errorString().isEmpty());

    // 再等一小段时间，确认没有继续“跳歌”把正常曲目也跳掉。
    QTest::qWait(700);
    QCOMPARE(m_controller->currentIndex(), 1);
}

void TestIntegration::test_threeBadFilesStop()
{
    // 连续三首坏文件必须停住，不能像旧版那样在坏文件间无限循环。
    QList<QUrl> urls;
    for (int i = 0; i < 3; ++i) {
        const QString path = badMp3Path(QStringLiteral("bad-%1.mp3").arg(i));
        QVERIFY(!path.isEmpty());
        urls.append(QUrl::fromLocalFile(path));
    }
    urls.append(QUrl::fromLocalFile(m_audioFiles.at(1)));

    m_controller->playlist()->clear();
    QCOMPARE(m_controller->playlist()->addUrls(urls), 0);
    m_controller->setLoopMode(PlayerController::RepeatList);
    m_controller->playIndex(0);

    QTRY_VERIFY_WITH_TIMEOUT(m_controller->currentIndex() == 2, 10000);
    QTRY_VERIFY_WITH_TIMEOUT(!m_controller->playing(), 5000);
    QVERIFY(!m_controller->errorString().isEmpty());

    // 不再自动跳向第 4 首（正常曲），也不会回到第 0 首。
    QTest::qWait(700);
    QCOMPARE(m_controller->currentIndex(), 2);
    QVERIFY(!m_controller->playing());
}

void TestIntegration::test_removeCurrentAdjustsSelection()
{
    m_controller->playlist()->clear();
    QCOMPARE(m_controller->playlist()->addUrls(
                 {QUrl::fromLocalFile(m_audioFiles.at(0)),
                  QUrl::fromLocalFile(m_audioFiles.at(1)),
                  QUrl::fromLocalFile(m_audioFiles.at(2))}),
             0);
    m_controller->playIndex(1);
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->currentIndex() == 1, 3000);
    m_controller->stop();

    // 删除当前曲：停止并选中“顶上来”的同位置曲，不自动播放。
    m_controller->playlist()->removeAt(1);
    QCOMPARE(m_controller->currentIndex(), 1);
    QVERIFY(!m_controller->playing());

    // 删除当前曲之前的行：当前下标前移一位。
    m_controller->playlist()->removeAt(0);
    QCOMPARE(m_controller->currentIndex(), 0);

    m_controller->playlist()->clear();
    QCOMPARE(m_controller->currentIndex(), -1);
}

void TestIntegration::test_restorePausedTrack()
{
    // 模拟“无参数二次启动”：歌单存在、currentIndex 已保存，但只装载暂停。
    m_controller->playlist()->clear();
    QCOMPARE(m_controller->playlist()->addUrls(
                 {QUrl::fromLocalFile(m_audioFiles.at(0)),
                  QUrl::fromLocalFile(m_audioFiles.at(1))}),
             0);
    m_controller->playIndex(1);
    QTRY_VERIFY_WITH_TIMEOUT(m_controller->currentIndex() == 1, 3000);
    m_controller->stop();

    m_controller->restorePausedTrack();
    QCOMPARE(m_controller->currentIndex(), 1);
    QVERIFY(!m_controller->playing());
    QCOMPARE(m_controller->position(), 0);
}

void TestIntegration::test_settingsRoundTrip()
{
    m_controller->setVolume(0.42);
    m_controller->setMuted(false); // 先翻转一次，确保 round-trip 真的写盘
    m_controller->setMuted(true);
    m_controller->setLoopMode(PlayerController::RepeatOne);

    QSettings settings;
    settings.sync();
    QCOMPARE(settings.value(QStringLiteral("playback/volume")).toDouble(), 0.42);
    QCOMPARE(settings.value(QStringLiteral("playback/muted")).toBool(), true);
    QCOMPARE(settings.value(QStringLiteral("playback/loopMode")).toInt(),
             int(PlayerController::RepeatOne));
}

int main(int argc, char *argv[])
{
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication app(argc, argv);
    TestIntegration test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_integration.moc"