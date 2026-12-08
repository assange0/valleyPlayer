#ifndef PLAYERCONTROLLER_H
#define PLAYERCONTROLLER_H

#include <QAudioOutput>
#include <QImage>
#include <QMediaPlayer>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#include "playlistmodel.h"
#include "settingsstore.h"

class QQmlEngine;
class QJSEngine;

/*
 * QML 侧唯一门面：Player。
 *
 * 职责：媒体后端、当前曲目、播放模式、错误/跳过策略、收藏。
 * 播放列表数据和 QSettings 分别由 PlaylistModel / SettingsStore 承担。
 *
 * 单例由 C++ 持有（挂在 QCoreApplication 属性上），QML create() 返回同一
 * 实例，这样 main、截图工具、集成测试和 QML 不会各拿一份状态。
 */
class PlayerController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Player)
    QML_SINGLETON

    Q_PROPERTY(PlaylistModel *playlist READ playlist CONSTANT)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(QString positionText READ positionText NOTIFY positionChanged)
    Q_PROPERTY(QString durationText READ durationText NOTIFY durationChanged)
    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(float volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ isMuted WRITE setMuted NOTIFY mutedChanged)
    Q_PROPERTY(QString title READ title NOTIFY metaDataChanged)
    Q_PROPERTY(QString artist READ artist NOTIFY metaDataChanged)
    Q_PROPERTY(QString album READ album NOTIFY metaDataChanged)
    Q_PROPERTY(QString subtitle READ subtitle NOTIFY metaDataChanged)
    Q_PROPERTY(QString coverSource READ coverSource NOTIFY metaDataChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(int playbackMode READ playbackMode WRITE setPlaybackMode NOTIFY playbackModeChanged)
    Q_PROPERTY(bool currentFavorite READ currentFavorite NOTIFY currentFavoriteChanged)
    Q_PROPERTY(QUrl musicFolder READ musicFolder CONSTANT)

public:
    // 数值与旧版 QML、LoopPolicy::Mode 保持一致，1..4。
    enum PlaybackMode {
        RepeatOnce = 1,
        Sequential = 2,
        LoopAll = 3,
        Shuffle = 4
    };
    Q_ENUM(PlaybackMode)

    static PlayerController *instance();
    static PlayerController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    PlaylistModel *playlist() const { return m_playlist; }
    int currentIndex() const { return m_currentIndex; }
    qint64 position() const;
    qint64 duration() const;
    QString positionText() const;
    QString durationText() const;
    bool isPlaying() const;
    float volume() const;
    bool isMuted() const;
    QString title() const;
    QString artist() const;
    QString album() const;
    QString subtitle() const;
    QString coverSource() const;
    QString lastError() const { return m_lastError; }
    int playbackMode() const { return m_playbackMode; }
    bool currentFavorite() const;
    QUrl musicFolder() const;

    QImage coverImage() const { return m_coverImage; }

    void setVolume(float volume);
    void setMuted(bool muted);
    void setPlaybackMode(int mode);

    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void togglePlay();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void seek(qint64 ms);
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void playAt(int index);
    Q_INVOKABLE void addFiles(const QList<QUrl> &urls);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void clearPlaylist();
    Q_INVOKABLE void cyclePlaybackMode();
    Q_INVOKABLE void toggleFavorite();
    Q_INVOKABLE void toggleMute();

signals:
    void currentIndexChanged();
    void positionChanged();
    void durationChanged();
    void playingChanged();
    void volumeChanged();
    void mutedChanged();
    void metaDataChanged();
    void lastErrorChanged();
    void playbackModeChanged();
    void currentFavoriteChanged();

private:
    explicit PlayerController(QObject *parent = nullptr);
    Q_DISABLE_COPY_MOVE(PlayerController)

    void setCurrentIndex(int index);
    void clearCurrentTrack();
    void handleMediaError(QMediaPlayer::Error error, const QString &message);
    bool advanceAfterError();
    int nextPlayableForMode(int from, int direction, bool manual) const;
    int randomPlayableIndex(int exclude) const;
    void handleEndOfMedia();
    void refreshCurrentMetadata();
    void refreshCover();
    void setError(const QString &message);
    void clearError();

    void scheduleIndexSave();
    void savePlaylist();
    void saveFavorites();
    void savePlayback();
    void saveAll();
    void loadState();

    static QString formatTime(qint64 ms);
    static QString favoriteKey(const QUrl &url);

    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audioOutput = nullptr;
    PlaylistModel *m_playlist = nullptr;
    SettingsStore m_settings;
    QTimer m_indexSaveTimer;

    int m_currentIndex = -1;
    int m_playbackMode = LoopAll;
    bool m_wantPlay = false;
    bool m_loading = false;
    int m_skipAttempts = 0;
    float m_lastAudibleVolume = 0.7f;

    QSet<QString> m_favorites;
    QImage m_coverImage;
    int m_coverRevision = 0;
    QString m_lastError;
};

#endif // PLAYERCONTROLLER_H