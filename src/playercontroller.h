#pragma once

#include <QAudioOutput>
#include <QImage>
#include <QList>
#include <QMediaPlayer>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#include "looppolicy.h"
#include "playlistmodel.h"

class QQmlEngine;
class QJSEngine;

/*
 * PlayerController —— 播放状态与媒体后端（M1）。
 *
 * QML_SINGLETON + 自定义 create() 的意义：
 *  - 默认的 QML 单例由 QQmlEngine 持有（JavaScriptOwnership），引擎销毁时
 *    可能删除它；本类还要被 main.cpp、集成测试直接访问，因此采用 C++ 持有
 *    的函数内静态实例（function-local static），并在 create() 里显式设置
 *    QJSEngine::CppOwnership，告诉引擎“不要 delete 我”。
 *  - 这样 `PlayerController` 在 QML 里仍是模块单例，C++ 侧
 *    `PlayerController::instance()` 也拿到同一个对象，app 启动参数注入与
 *    集成测试都不需要经过 QML 引擎。
 *
 * controller 拥有 PlaylistModel 子对象，并通过 readonly playlist 属性暴露：
 * QML 写 `PlayerController.playlist.addUrls(...)`，不在单例之间互相查找。
 */
class PlayerController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(PlaylistModel *playlist READ playlist CONSTANT)

    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(bool seekable READ seekable NOTIFY seekableChanged)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY mutedChanged)
    Q_PROPERTY(LoopMode loopMode READ loopMode WRITE setLoopMode NOTIFY loopModeChanged)
    Q_PROPERTY(QString loopModeName READ loopModeName NOTIFY loopModeChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(QString artist READ artist NOTIFY artistChanged)
    Q_PROPERTY(QString album READ album NOTIFY albumChanged)
    Q_PROPERTY(QImage coverImage READ coverImage NOTIFY coverChanged)
    Q_PROPERTY(bool hasCover READ hasCover NOTIFY coverChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorChanged)
    Q_PROPERTY(QUrl currentUrl READ currentUrl NOTIFY currentIndexChanged)
    Q_PROPERTY(QStringList favoriteUrls READ favoriteUrls NOTIFY favoritesChanged)

public:
    // 数值与 LoopPolicy::LoopMode 一一对应；Q_ENUM 让 QML 能写
    // PlayerController.RepeatOne，而不是旧版的魔法数 1..4。
    enum LoopMode {
        Sequential = 0,
        RepeatList,
        RepeatOne,
        Shuffle
    };
    Q_ENUM(LoopMode)

    static PlayerController *instance();
    static PlayerController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    PlaylistModel *playlist() const { return m_playlist; }

    bool playing() const { return m_playing; }
    qint64 position() const { return m_position; }
    qint64 duration() const { return m_duration; }
    bool seekable() const { return m_seekable; }
    double volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    LoopMode loopMode() const { return m_loopMode; }
    QString loopModeName() const;
    int currentIndex() const { return m_currentIndex; }
    QString title() const { return m_title; }
    QString artist() const { return m_artist; }
    QString album() const { return m_album; }
    QImage coverImage() const { return m_coverImage; }
    bool hasCover() const { return !m_coverImage.isNull(); }
    bool loading() const { return m_loading; }
    QString errorString() const { return m_errorString; }
    QUrl currentUrl() const;
    QStringList favoriteUrls() const { return m_favorites; }

    void setVolume(double volume);
    void setMuted(bool muted);
    void setLoopMode(LoopMode mode);

    Q_INVOKABLE void playIndex(int index);
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seek(qint64 position);
    Q_INVOKABLE void cycleLoopMode();

    // 收藏只存 URL key（收藏库视图不属于本轮范围），按真实曲目 URL 去重。
    Q_INVOKABLE bool isFavorite(const QUrl &url) const;
    // 返回操作后的收藏状态：true=已收藏，false=已取消；空 URL 原样返回 false。
    Q_INVOKABLE bool toggleFavorite(const QUrl &url);

    // 无命令行参数时由 main 调用：恢复歌单和 currentIndex，但停在暂停态，
    // 不自动出声（§3.2 / M1 验收）。
    Q_INVOKABLE void restorePausedTrack();

    // 停止当前播放但保留当前下标与显示信息；清理歌单、测试和错误处理共用。
    Q_INVOKABLE void stop();

signals:
    void playingChanged();
    void positionChanged();
    void durationChanged();
    void seekableChanged();
    void volumeChanged();
    void mutedChanged();
    void loopModeChanged();
    void currentIndexChanged();
    void titleChanged();
    void artistChanged();
    void albumChanged();
    void coverChanged();
    void loadingChanged();
    void errorChanged();
    void favoritesChanged();

private:
    explicit PlayerController(QObject *parent = nullptr);

    LoopPolicy::LoopMode policyMode() const;
    int randomShuffleIndex() const;
    int nextIndexForMode(bool recordShuffleHistory);
    int previousIndexForMode();
    void startTrack(int index, bool automatic);
    void handleEndOfMedia();
    void handlePlaybackError(const QString &message);
    void setCurrentIndexInternal(int index);
    void setMetadata(const QString &title, const QString &artist, const QString &album);
    void setCoverImage(const QImage &cover);
    void setLoading(bool loading);
    void updateFallbackMetadata();
    void applyMetaData();

    QAudioOutput m_audio; // 先声明 audio，保证 player 先析构
    QMediaPlayer m_player;
    PlaylistModel *m_playlist = nullptr;
    QSettings m_settings;

    bool m_playing = false;
    qint64 m_position = 0;
    qint64 m_duration = 0;
    bool m_seekable = false;
    double m_volume = 0.7;
    bool m_muted = false;
    LoopMode m_loopMode = Sequential;
    int m_currentIndex = -1;
    QString m_title;
    QString m_artist;
    QString m_album;
    QImage m_coverImage;
    bool m_loading = false;
    QString m_errorString;
    QStringList m_favorites;
    int m_consecutiveFailures = 0;
    bool m_handlingEndOfMedia = false;
    QList<int> m_shuffleHistory;

    Q_DISABLE_COPY(PlayerController)
};