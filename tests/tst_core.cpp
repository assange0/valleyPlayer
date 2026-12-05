#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "looppolicy.h"
#include "nameparser.h"
#include "playlistmodel.h"

/*
 * L1 单元测试：不启动 QML/媒体，只验证纯逻辑与 model 信号粒度。
 * QStandardPaths::setTestModeEnabled(true) 把 AppDataLocation 指到测试目录，
 * 避免污染真实歌单；每个用例前删除 playlist.json。
 */
class TestCore : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();

    void test_addUrlsDedupAndFilter();
    void test_removeAndClearSignals();
    void test_move();
    void test_durations();
    void test_persistenceRoundTrip();

    void test_parseFileName_data();
    void test_parseFileName();

    void test_loopPolicy_data();
    void test_loopPolicy();

private:
    QString createFile(const QString &name);
    QUrl fileUrl(const QString &path) const;

    QTemporaryDir m_dir;
};

QString TestCore::createFile(const QString &name)
{
    const QString path = QDir(m_dir.path()).filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write("not real audio, only for existence checks");
    file.close();
    return path;
}

QUrl TestCore::fileUrl(const QString &path) const
{
    return QUrl::fromLocalFile(path);
}

void TestCore::initTestCase()
{
    QVERIFY(m_dir.isValid());
    QStandardPaths::setTestModeEnabled(true);
    QFile::remove(PlaylistModel::storageFilePath());
}

void TestCore::init()
{
    // 每个用例从空歌单开始；model 析构时的 flush 也不会把上个用例带进来。
    QFile::remove(PlaylistModel::storageFilePath());
}

void TestCore::test_addUrlsDedupAndFilter()
{
    PlaylistModel model;
    const QString a = createFile(QStringLiteral("A.mp3"));
    const QString b = createFile(QStringLiteral("B.mp3"));
    const QString c = createFile(QStringLiteral("C.mp3"));
    QVERIFY(!a.isEmpty() && !b.isEmpty() && !c.isEmpty());

    QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);

    const QUrl missing = QUrl::fromLocalFile(QDir(m_dir.path()).filePath(QStringLiteral("missing.mp3")));
    const int first = model.addUrls({fileUrl(a), fileUrl(b), fileUrl(a), missing, fileUrl(c)});

    QCOMPARE(first, 0);
    QCOMPARE(model.count(), 3);
    QCOMPARE(inserted.count(), 1);
    QCOMPARE(reset.count(), 0);

    // 已存在的文件再次加入 + 新文件：只插一行，返回新行下标。
    const QString d = createFile(QStringLiteral("D.mp3"));
    QCOMPARE(model.addUrls({fileUrl(a), fileUrl(d)}), 3);
    QCOMPARE(model.count(), 4);
    QCOMPARE(inserted.count(), 2);
    QCOMPARE(reset.count(), 0);

    // 全部重复时返回 -1，不产生多余信号。
    QCOMPARE(model.addUrls({fileUrl(a), fileUrl(b)}), -1);
    QCOMPARE(inserted.count(), 2);

    QCOMPARE(model.index(0, 0).data(PlaylistModel::TitleRole).toString(), QStringLiteral("A"));
    QCOMPARE(model.index(0, 0).data(PlaylistModel::UrlRole).toUrl(),
             QUrl::fromLocalFile(QFileInfo(a).canonicalFilePath()));
    QCOMPARE(model.index(0, 0).data(PlaylistModel::FileNameRole).toString(), QStringLiteral("A.mp3"));
}

void TestCore::test_removeAndClearSignals()
{
    PlaylistModel model;
    const QString a = createFile(QStringLiteral("A.mp3"));
    const QString b = createFile(QStringLiteral("B.mp3"));
    const QString c = createFile(QStringLiteral("C.mp3"));
    QCOMPARE(model.addUrls({fileUrl(a), fileUrl(b), fileUrl(c)}), 0);
    QCOMPARE(model.count(), 3);

    QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);

    model.removeAt(1);
    QCOMPARE(model.count(), 2);
    QCOMPARE(removed.count(), 1);
    QCOMPARE(reset.count(), 0);
    QCOMPARE(model.index(1, 0).data(PlaylistModel::TitleRole).toString(), QStringLiteral("C"));

    model.removeAt(99); // 越界：安静返回
    QCOMPARE(model.count(), 2);
    QCOMPARE(removed.count(), 1);

    model.clear();
    QCOMPARE(model.count(), 0);
    QCOMPARE(removed.count(), 2);
    QCOMPARE(reset.count(), 0);

    model.clear(); // 空表清空不产生信号
    QCOMPARE(removed.count(), 2);
}

void TestCore::test_move()
{
    PlaylistModel model;
    const QString a = createFile(QStringLiteral("A.mp3"));
    const QString b = createFile(QStringLiteral("B.mp3"));
    const QString c = createFile(QStringLiteral("C.mp3"));
    QCOMPARE(model.addUrls({fileUrl(a), fileUrl(b), fileUrl(c)}), 0);

    QSignalSpy moved(&model, &QAbstractItemModel::rowsMoved);
    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);

    model.move(0, 2);
    QCOMPARE(moved.count(), 1);
    QCOMPARE(reset.count(), 0);
    QCOMPARE(model.index(0, 0).data(PlaylistModel::TitleRole).toString(), QStringLiteral("B"));
    QCOMPARE(model.index(1, 0).data(PlaylistModel::TitleRole).toString(), QStringLiteral("C"));
    QCOMPARE(model.index(2, 0).data(PlaylistModel::TitleRole).toString(), QStringLiteral("A"));

    model.move(2, 0);
    QCOMPARE(model.index(0, 0).data(PlaylistModel::TitleRole).toString(), QStringLiteral("A"));
}

void TestCore::test_durations()
{
    PlaylistModel model;
    const QString a = createFile(QStringLiteral("A.mp3"));
    const QString b = createFile(QStringLiteral("B.mp3"));
    QCOMPARE(model.addUrls({fileUrl(a), fileUrl(b)}), 0);
    QCOMPARE(model.totalDuration(), 0);

    QSignalSpy dataChanged(&model, &QAbstractItemModel::dataChanged);
    model.setDuration(0, 1200);
    model.setDuration(1, 3400);
    QCOMPARE(model.totalDuration(), 4600);
    QCOMPARE(model.index(0, 0).data(PlaylistModel::DurationRole).toLongLong(), 1200);
    QCOMPARE(dataChanged.count(), 2);

    model.setDuration(0, 1200); // 同值不重复通知
    QCOMPARE(dataChanged.count(), 2);

    model.removeAt(1);
    QCOMPARE(model.totalDuration(), 1200);
}

void TestCore::test_persistenceRoundTrip()
{
    const QString path = PlaylistModel::storageFilePath();
    QFile::remove(path);

    const QString a = createFile(QStringLiteral("Artist - Title.mp3"));
    const QString b = createFile(QStringLiteral("纯音乐 - 上海滩 - 钢琴版纯音乐.mp3"));

    {
        PlaylistModel model;
        QCOMPARE(model.addUrls({fileUrl(a), fileUrl(b)}), 0);
        model.setDuration(0, 1000);
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(path), 3000);
    }

    PlaylistModel restored;
    QCOMPARE(restored.count(), 2);
    QCOMPARE(restored.index(0, 0).data(PlaylistModel::UrlRole).toUrl(),
             QUrl::fromLocalFile(QFileInfo(a).canonicalFilePath()));
    QCOMPARE(restored.index(1, 0).data(PlaylistModel::UrlRole).toUrl(),
             QUrl::fromLocalFile(QFileInfo(b).canonicalFilePath()));
    QCOMPARE(restored.index(0, 0).data(PlaylistModel::TitleRole).toString(), QStringLiteral("Title"));
    QCOMPARE(restored.index(0, 0).data(PlaylistModel::ArtistRole).toString(), QStringLiteral("Artist"));
    QCOMPARE(restored.index(1, 0).data(PlaylistModel::TitleRole).toString(),
             QStringLiteral("上海滩 - 钢琴版纯音乐"));
    QCOMPARE(restored.totalDuration(), 1000);
}

void TestCore::test_parseFileName_data()
{
    QTest::addColumn<QString>("fileName");
    QTest::addColumn<QString>("title");
    QTest::addColumn<QString>("artist");

    QTest::newRow("artist-title") << QStringLiteral("Artist - Title.mp3")
                                  << QStringLiteral("Title") << QStringLiteral("Artist");
    QTest::newRow("multi-dash") << QStringLiteral("纯音乐 - 上海滩 - 钢琴版纯音乐.mp3")
                                << QStringLiteral("上海滩 - 钢琴版纯音乐") << QStringLiteral("纯音乐");
    QTest::newRow("no-dash") << QStringLiteral("NoDash Song.flac")
                             << QStringLiteral("NoDash Song") << QString();
    QTest::newRow("cjk-no-spaces-hyphen") << QStringLiteral("王菲-我也不想这样.ape")
                                          << QStringLiteral("王菲-我也不想这样") << QString();
    QTest::newRow("cjk-numbered") << QStringLiteral("01 完美的一天.flac")
                                  << QStringLiteral("01 完美的一天") << QString();
    QTest::newRow("real-cjk") << QStringLiteral("安琴 - 传奇.mp3")
                              << QStringLiteral("传奇") << QStringLiteral("安琴");
    QTest::newRow("real-wav") << QStringLiteral("林志炫 - 你的样子.wav")
                              << QStringLiteral("你的样子") << QStringLiteral("林志炫");
    QTest::newRow("no-extension") << QStringLiteral("Just A Name")
                                  << QStringLiteral("Just A Name") << QString();
    QTest::newRow("empty-artist") << QStringLiteral(" - Broken.mp3")
                                  << QStringLiteral(" - Broken") << QString();
}

void TestCore::test_parseFileName()
{
    QFETCH(QString, fileName);
    QFETCH(QString, title);
    QFETCH(QString, artist);

    const ParsedTrackName parsed = NameParser::parseFileName(
        QUrl::fromLocalFile(QStringLiteral("/tmp/") + fileName));
    QCOMPARE(parsed.title, title);
    QCOMPARE(parsed.artist, artist);
}

void TestCore::test_loopPolicy_data()
{
    QTest::addColumn<int>("mode");
    QTest::addColumn<int>("current");
    QTest::addColumn<int>("count");
    QTest::addColumn<int>("next");
    QTest::addColumn<int>("previous");

    const int sequential = int(LoopPolicy::LoopMode::Sequential);
    const int repeatList = int(LoopPolicy::LoopMode::RepeatList);
    const int repeatOne = int(LoopPolicy::LoopMode::RepeatOne);
    const int shuffle = int(LoopPolicy::LoopMode::Shuffle);

    QTest::newRow("seq-middle") << sequential << 1 << 3 << 2 << 0;
    QTest::newRow("seq-last") << sequential << 2 << 3 << -1 << 1;
    QTest::newRow("seq-first-prev") << sequential << 0 << 3 << 1 << -1;
    QTest::newRow("seq-single") << sequential << 0 << 1 << -1 << -1;
    QTest::newRow("seq-empty") << sequential << 0 << 0 << -1 << -1;
    QTest::newRow("seq-invalid-current") << sequential << -1 << 3 << -1 << -1;

    QTest::newRow("list-wrap") << repeatList << 2 << 3 << 0 << 1;
    QTest::newRow("list-first-prev") << repeatList << 0 << 3 << 1 << 2;
    QTest::newRow("list-single") << repeatList << 0 << 1 << 0 << 0;
    QTest::newRow("list-empty") << repeatList << 0 << 0 << -1 << -1;

    QTest::newRow("one-middle") << repeatOne << 1 << 3 << 1 << 1;
    QTest::newRow("one-single") << repeatOne << 0 << 1 << 0 << 0;
    QTest::newRow("one-empty") << repeatOne << 0 << 0 << -1 << -1;

    // 纯函数对 Shuffle 返回 current 作为占位；随机/回退栈在 controller。
    QTest::newRow("shuffle-placeholder") << shuffle << 1 << 3 << 1 << 1;
    QTest::newRow("shuffle-single") << shuffle << 0 << 1 << 0 << 0;
    QTest::newRow("shuffle-empty") << shuffle << 0 << 0 << -1 << -1;
}

void TestCore::test_loopPolicy()
{
    QFETCH(int, mode);
    QFETCH(int, current);
    QFETCH(int, count);
    QFETCH(int, next);
    QFETCH(int, previous);

    const auto loopMode = static_cast<LoopPolicy::LoopMode>(mode);
    QCOMPARE(LoopPolicy::nextIndex(loopMode, current, count), next);
    QCOMPARE(LoopPolicy::previousIndex(loopMode, current, count), previous);
}

QTEST_GUILESS_MAIN(TestCore)
#include "tst_core.moc"