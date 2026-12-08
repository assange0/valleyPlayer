#include <QDir>
#include <QFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "playercontroller.h"

/*
 * 启动恢复测试：配置里的文件即使暂时不存在，也必须保留在列表中并标记
 * Missing；不能像旧版一样在 loadState 阶段静默删掉。
 */
class TestState : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void restoredMissingTrackIsKept();
    void cleanupTestCase();

private:
    QTemporaryDir m_dir;
    QString m_validPath;
};

void TestState::initTestCase()
{
    QVERIFY(m_dir.isValid());
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setOrganizationName(QStringLiteral("ValleyPlayerTests"));
    QCoreApplication::setApplicationName(QStringLiteral("tst_state"));
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path());
    QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_dir.path());

    m_validPath = QDir(m_dir.path()).filePath(QStringLiteral("valid track.wav"));
    QFile valid(m_validPath);
    QVERIFY(valid.open(QIODevice::WriteOnly));
    valid.write("not real audio");
    valid.close();

    const QString missingPath = QDir(m_dir.path()).filePath(QStringLiteral("missing.mp3"));
    QSettings settings;
    settings.clear();
    settings.setValue(QStringLiteral("playlist/urls"),
                      QStringList{QUrl::fromLocalFile(missingPath).toString(),
                                  QUrl::fromLocalFile(m_validPath).toString()});
    settings.setValue(QStringLiteral("playlist/currentIndex"), 1);
    settings.setValue(QStringLiteral("favorites/urls"),
                      QStringList{QDir::cleanPath(m_validPath)});
    settings.sync();
}

void TestState::restoredMissingTrackIsKept()
{
    PlayerController *player = PlayerController::instance();
    QCOMPARE(player->playlist()->count(), 2);
    QCOMPARE(player->playlist()->availabilityAt(0), PlaylistModel::Missing);
    QCOMPARE(player->currentIndex(), 1);
    QCOMPARE(player->isPlaying(), false);
    QVERIFY(player->currentFavorite());

    // 缺失条目仍可通过索引访问，说明它没有被静默删除。
    QVERIFY(!player->playlist()->urlAt(0).isEmpty());
}

void TestState::cleanupTestCase()
{
    PlayerController *player = PlayerController::instance();
    player->stop();
    player->clearPlaylist();
}

QTEST_MAIN(TestState)

#include "tst_state.moc"