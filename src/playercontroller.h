#ifndef PLAYERCONTROLLER_H
#define PLAYERCONTROLLER_H

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QObject>
#include <QSet>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#include "playlistmodel.h"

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
    Q_PROPERTY(QString title READ title NOTIFY metaDataChanged)
    Q_PROPERTY(QString artist READ artist NOTIFY metaDataChanged)
    Q_PROPERTY(QString album READ album NOTIFY metaDataChanged)
    Q_PROPERTY(QString subtitle READ subtitle NOTIFY metaDataChanged)
    Q_PROPERTY(QString coverSource READ coverSource NOTIFY metaDataChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)
    Q_PROPERTY(int playbackMode READ playbackMode WRITE setPlaybackMode NOTIFY playbackModeChanged)
    Q_PROPERTY(bool currentFavorite READ currentFavorite NOTIFY currentFavoriteChanged)

public:
    // 数值与旧 QML 中 playList.playbackMode 保持一致，图标映射逻辑不用动
    enum PlaybackMode {
        RepeatOnce  = 1,   // 单曲循环 -> Loop.svg
        Sequential = 2,   // 顺序播放 -> ListLoop.svg
        LoopAll    = 3,   // 列表循环 -> Sequential.svg
        Shuffle    = 4    // 随机播放 -> Shuffle.svg
    };
    Q_ENUM(PlaybackMode)

    explicit PlayerController(QObject *parent = nullptr);

    PlaylistModel *playlist() const;
    int currentIndex() const;
    qint64 position() const;
    qint64 duration() const;
    QString positionText() const;
    QString durationText() const;
    bool isPlaying() const;
    float volume() const;
    QString title() const;
    QString artist() const;
    QString album() const;
    QString subtitle() const;
    QString coverSource() const;
    QString errorString() const;
    int playbackMode() const;
    bool currentFavorite() const;

    void setVolume(float volume);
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

signals:
    void currentIndexChanged();
    void positionChanged();
    void durationChanged();
    void playingChanged();
    void volumeChanged();
    void metaDataChanged();
    void errorStringChanged();
    void playbackModeChanged();
    void currentFavoriteChanged();

private:
    void setCurrentIndex(int index);
    void handleEndOfMedia();
    void handleError();
    static QString formatTime(qint64 ms);
    void loadState();
    void saveState();
    static QString favoriteKey(const QUrl &url);

    QMediaPlayer *m_player;
    QAudioOutput *m_audioOutput;
    PlaylistModel *m_playlist;
    int m_currentIndex = -1;
    int m_playbackMode = LoopAll;
    QSet<QString> m_favorites;   // 按歌曲文件路径记忆的喜欢集合，独立于播放列表
};

#endif // PLAYERCONTROLLER_H
