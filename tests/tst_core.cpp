#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "looppolicy.h"
#include "nameparser.h"
#include "playlistmodel.h"
#include "playlistfiltermodel.h"
#include "playercontroller.h"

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
    void test_thousandTracksPerformance();
    void test_playlistFilterModel();
    void test_currentIndexMigration();
    void test_favoritesRoundTripAndDedup();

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
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayerTests"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_core"));
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_dir.path());
    QFile::remove(PlaylistModel::storageFilePath());
}

void TestCore::init()
{
    // 每个用例从空歌单开始；model 析构时的 flush 也不会把上个用例带进来。
    QFile::remove(PlaylistModel::storageFilePath());
    QSettings settings;
    settings.clear();
    settings.sync();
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
        model.setSavedCurrentIndex(1);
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
    QCOMPARE(restored.savedCurrentIndex(), 1);
}

void TestCore::test_thousandTracksPerformance()
{
    const QString perfDir = QDir(m_dir.path()).filePath(QStringLiteral("perf1000"));
    QVERIFY(QDir().mkpath(perfDir));

    QList<QUrl> urls;
    urls.reserve(1000);
    for (int i = 0; i < 1000; ++i) {
        const QString path = QDir(perfDir).filePath(
            QStringLiteral("track_%1.mp3").arg(i, 4, 10, QLatin1Char('0')));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly)); // 零字节，addUrls 只做存在性检查
        file.close();
        urls.append(QUrl::fromLocalFile(path));
    }

    PlaylistModel model;
    QSignalSpy inserted(&model, &QAbstractItemModel::rowsInserted);
    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);

    QElapsedTimer timer;
    timer.start();
    const int first = model.addUrls(urls);
    const qint64 elapsed = timer.elapsed();

    QCOMPARE(first, 0);
    QCOMPARE(model.count(), 1000);
    QCOMPARE(inserted.count(), 1);
    QCOMPARE(reset.count(), 0);
    QVERIFY2(elapsed < 200, qPrintable(QStringLiteral("addUrls(1000) took %1ms").arg(elapsed)));

    QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
    QSignalSpy clearReset(&model, &QAbstractItemModel::modelReset);
    model.clear();
    QCOMPARE(model.count(), 0);
    QCOMPARE(removed.count(), 1);
    QCOMPARE(clearReset.count(), 0);
}

void TestCore::test_playlistFilterModel()
{
    PlaylistModel source;
    const QString a = createFile(QStringLiteral("Alpha - One.mp3"));
    const QString b = createFile(QStringLiteral("beta - Two.mp3"));
    QCOMPARE(source.addUrls({fileUrl(a), fileUrl(b)}), 0);

    PlaylistFilterModel filter;
    filter.setSourceModel(&source);
    QCOMPARE(filter.rowCount(), 2);

    filter.setFilterText(QStringLiteral("one"));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.index(0, 0).data(PlaylistModel::TitleRole).toString(), QStringLiteral("One"));

    // 大小写不敏感，且匹配 artist（Alpha 在左侧 artist）。
    filter.setFilterText(QStringLiteral("ALPHA"));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.index(0, 0).data(PlaylistModel::ArtistRole).toString(), QStringLiteral("Alpha"));

    filter.setFilterText(QStringLiteral("two"));
    QCOMPARE(filter.rowCount(), 1);
    QCOMPARE(filter.sourceRow(0), 1);
    QCOMPARE(filter.proxyRow(1), 0);

    filter.setFilterText(QString());
    QCOMPARE(filter.rowCount(), 2);
}

void TestCore::test_currentIndexMigration()
{
    const QString path = PlaylistModel::storageFilePath();
    QFile::remove(path);

    const QString a = createFile(QStringLiteral("Migrated - Track.mp3"));
    QJsonObject entry;
    entry.insert(QStringLiteral("url"), QUrl::fromLocalFile(a).toString());
    entry.insert(QStringLiteral("duration"), 0);
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("entries"), QJsonArray{entry});
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(QJsonDocument(root).toJson());
    file.close();

    QSettings legacy;
    legacy.setValue(QStringLiteral("playback/currentIndex"), 1);
    legacy.sync();

    PlaylistModel model;
    QCOMPARE(model.savedCurrentIndex(), 1);
    QVERIFY(!legacy.contains(QStringLiteral("playback/currentIndex")));
}

void TestCore::test_favoritesRoundTripAndDedup()
{
    const QString a = createFile(QStringLiteral("Fav A.mp3"));
    const QString b = createFile(QStringLiteral("Fav B.mp3"));
    const QString c = createFile(QStringLiteral("Fav C.mp3"));
    const QUrl ua = QUrl::fromLocalFile(QFileInfo(a).canonicalFilePath());
    const QUrl ub = QUrl::fromLocalFile(QFileInfo(b).canonicalFilePath());
    const QUrl uc = QUrl::fromLocalFile(QFileInfo(c).canonicalFilePath());

    // 预置重复 key，验证构造函数加载时去重；随后再验证 toggle 写回 QSettings。
    QSettings settings;
    settings.setValue(QStringLiteral("favorites/urls"),
                      QStringList{ua.toString(), ua.toString(), ub.toString()});
    settings.sync();

    PlayerController *controller = PlayerController::instance();
    QVERIFY(controller->isFavorite(ua));
    QVERIFY(controller->isFavorite(ub));
    QCOMPARE(controller->favoriteUrls().size(), 2);

    QVERIFY(controller->toggleFavorite(uc));
    QVERIFY(controller->isFavorite(uc));
    QCOMPARE(controller->favoriteUrls().count(uc.toString()), 1);

    settings.sync();
    const QStringList stored = settings.value(QStringLiteral("favorites/urls")).toStringList();
    QVERIFY(stored.contains(uc.toString()));
    QCOMPARE(stored.count(uc.toString()), 1);

    QVERIFY(!controller->toggleFavorite(uc));
    QVERIFY(!controller->isFavorite(uc));

    // 取消再收藏不能在列表里留下重复 key。
    QVERIFY(!controller->toggleFavorite(ua));
    QVERIFY(controller->toggleFavorite(ua));
    QCOMPARE(controller->favoriteUrls().count(ua.toString()), 1);

    // 空 URL 不写入收藏。
    const int before = controller->favoriteUrls().size();
    QVERIFY(!controller->toggleFavorite(QUrl()));
    QCOMPARE(controller->favoriteUrls().size(), before);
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