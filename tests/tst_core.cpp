#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "looppolicy.h"
#include "nameparser.h"
#include "playlistmodel.h"
#include "settingsstore.h"
#include "playercontroller.h"

class TestCore : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();

    void playlistAddDedupeAndTitles();
    void playlistAvailabilityAndNavigation();
    void playlistRemoveClearSignals();
    void loopPolicyEdges();
    void nameParser();
    void settingsRoundTrip();

private:
    QString createFile(const QString &name);
    QUrl urlFor(const QString &path) const;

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

QUrl TestCore::urlFor(const QString &path) const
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
}

void TestCore::init()
{
    QSettings settings;
    settings.clear();
    settings.sync();
}

void TestCore::playlistAddDedupeAndTitles()
{
    PlaylistModel model;
    QSignalSpy countSpy(&model, &PlaylistModel::countChanged);

    const QString a = createFile(QStringLiteral("A.mp3"));
    const QString b = createFile(QStringLiteral("B.flac"));
    const QUrl missing = QUrl::fromLocalFile(QDir(m_dir.path()).filePath(QStringLiteral("missing.mp3")));

    QCOMPARE(model.addUrls({urlFor(a), urlFor(a), urlFor(b), missing, QUrl()}), 0);
    QCOMPARE(model.count(), 3);
    QCOMPARE(countSpy.count(), 1);
    QCOMPARE(model.titleAt(0), QStringLiteral("A"));
    QCOMPARE(model.titleAt(1), QStringLiteral("B"));
    QCOMPARE(model.availabilityAt(0), PlaylistModel::Available);
    QCOMPARE(model.availabilityAt(2), PlaylistModel::Missing);

    QCOMPARE(model.addUrls({urlFor(a)}), -1);
    QCOMPARE(model.count(), 3);
    QCOMPARE(countSpy.count(), 1);
}

void TestCore::playlistAvailabilityAndNavigation()
{
    PlaylistModel model;
    const QString a = createFile(QStringLiteral("A.mp3"));
    const QString b = createFile(QStringLiteral("B.mp3"));
    const QString c = createFile(QStringLiteral("C.mp3"));
    model.addUrls({urlFor(a), urlFor(b), urlFor(c)});

    model.setAvailability(0, PlaylistModel::Missing);
    QCOMPARE(model.nextPlayable(-1, 1, true), 1);
    QCOMPARE(model.nextPlayable(1, 1, true), 2);
    QCOMPARE(model.nextPlayable(2, 1, true), 1);
    QCOMPARE(model.nextPlayable(2, 1, false), -1);
    QCOMPARE(model.nextPlayable(1, -1, true), 2);
    QCOMPARE(model.nextPlayable(2, -1, true), 1);
    QCOMPARE(model.playableIndices(), (QList<int>{1, 2}));

    // 文件恢复后重新检查会从 Missing 回到 Available。
    model.refreshAvailability(0);
    QCOMPARE(model.availabilityAt(0), PlaylistModel::Available);
}

void TestCore::playlistRemoveClearSignals()
{
    PlaylistModel model;
    const QString a = createFile(QStringLiteral("A.mp3"));
    const QString b = createFile(QStringLiteral("B.mp3"));
    model.addUrls({urlFor(a), urlFor(b)});

    QSignalSpy removed(&model, &QAbstractItemModel::rowsRemoved);
    model.removeAt(0);
    QCOMPARE(model.count(), 1);
    QCOMPARE(removed.count(), 1);
    QCOMPARE(model.titleAt(0), QStringLiteral("B"));

    QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
    model.clear();
    QCOMPARE(model.count(), 0);
    QCOMPARE(reset.count(), 1);
}

void TestCore::loopPolicyEdges()
{
    using LoopPolicy::Mode;

    QCOMPARE(LoopPolicy::nextIndex(Mode::LoopAll, 0, 3, false), 1);
    QCOMPARE(LoopPolicy::nextIndex(Mode::LoopAll, 2, 3, false), 0);
    QCOMPARE(LoopPolicy::nextIndex(Mode::Sequential, 2, 3, false), -1);
    QCOMPARE(LoopPolicy::nextIndex(Mode::Sequential, 2, 3, true), 0);
    QCOMPARE(LoopPolicy::nextIndex(Mode::RepeatOnce, 1, 3, false), 1);
    QCOMPARE(LoopPolicy::nextIndex(Mode::RepeatOnce, 1, 3, true), 2);
    QCOMPARE(LoopPolicy::nextIndex(Mode::Shuffle, 1, 3, true), -1);

    QCOMPARE(LoopPolicy::previousIndex(Mode::LoopAll, 0, 3, false), 2);
    QCOMPARE(LoopPolicy::previousIndex(Mode::Sequential, 0, 3, false), -1);
    QCOMPARE(LoopPolicy::previousIndex(Mode::Sequential, 0, 3, true), 2);
    QCOMPARE(LoopPolicy::nextIndex(Mode::LoopAll, -1, 3, true), 0);
    QCOMPARE(LoopPolicy::previousIndex(Mode::LoopAll, -1, 3, true), 2);
}

void TestCore::nameParser()
{
    QCOMPARE(NameParser::displayTitle(QUrl::fromLocalFile(QStringLiteral("/music/a.b.mp3"))),
             QStringLiteral("a.b"));
    QCOMPARE(NameParser::displayTitle(QUrl::fromLocalFile(QStringLiteral("/music/noext"))),
             QStringLiteral("noext"));
    QCOMPARE(NameParser::displayTitle(QUrl()), QString());
}

void TestCore::settingsRoundTrip()
{
    SettingsStore store;
    store.savePlaylist({QStringLiteral("file:///a.mp3"), QStringLiteral("file:///b.mp3")}, 1);
    store.saveFavorites({QStringLiteral("/a.mp3")});
    store.savePlayback(PlayerController::Shuffle, 0.42, true);
    store.sync();

    const SettingsStore::Snapshot snapshot = store.load();
    QCOMPARE(snapshot.urls.size(), 2);
    QCOMPARE(snapshot.currentIndex, 1);
    QCOMPARE(snapshot.favorites, QStringList{QStringLiteral("/a.mp3")});
    QCOMPARE(snapshot.loopMode, PlayerController::Shuffle);
    QCOMPARE(snapshot.volume, 0.42);
    QCOMPARE(snapshot.muted, true);
}

QTEST_GUILESS_MAIN(TestCore)

#include "tst_core.moc"