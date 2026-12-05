#include "playercontroller.h"

#include "coverprovider.h"

#include <QCoreApplication>
#include <QJSEngine>
#include <QVariant>
#include <QQmlEngine>
#include <QMediaMetaData>
#include <QFileInfo>
#include <QUrl>
#include <QRandomGenerator>

namespace {

constexpr auto kVolumeKey = "playback/volume";
constexpr auto kMutedKey = "playback/muted";
constexpr auto kLoopModeKey = "playback/loopMode";
constexpr auto kFavoritesKey = "favorites/urls";

// 收藏 key 与 PlaylistModel 的 canonical URL 对齐：本地文件先 canonicalFilePath，
// 避免同一首歌经 symlink/相对路径进入收藏两次。QML 侧比较 currentUrl.toString()。
QString favoriteKey(const QUrl &url)
{
    if (!url.isValid())
        return QString();
    if (!url.isLocalFile())
        return url.toString();
    const QFileInfo info(url.toLocalFile());
    QString canonical = info.canonicalFilePath();
    if (canonical.isEmpty())
        canonical = info.absoluteFilePath();
    return canonical.isEmpty() ? QString() : QUrl::fromLocalFile(canonical).toString();
}

} // namespace

PlayerController::PlayerController(QObject *parent)
    : QObject(parent)
    , m_playlist(new PlaylistModel(this))
{
    m_player.setAudioOutput(&m_audio);

    // 启动恢复音量/静音/循环模式；QSettings 的 organization/application
    // 已由 main.cpp（以及集成测试）在创建单例前设置。
    m_volume = qBound(0.0, m_settings.value(kVolumeKey, 0.7).toDouble(), 1.0);
    m_muted = m_settings.value(kMutedKey, false).toBool();
    const int savedMode = qBound(0, m_settings.value(kLoopModeKey, int(Sequential)).toInt(), 3);
    m_loopMode = static_cast<LoopMode>(savedMode);
    m_audio.setVolume(m_volume);
    m_audio.setMuted(m_muted);

    m_favorites = m_settings.value(kFavoritesKey).toStringList();
    m_favorites.removeDuplicates();

    // currentIndex 由 PlaylistModel 的 savedCurrentIndex 负责（M3 起跟歌单
    // 同一个 JSON 原子落盘）；这里不预设 current，等无参启动时 restorePausedTrack()。
    m_currentIndex = -1;

    connect(&m_player, &QMediaPlayer::positionChanged, this, [this](qint64 position) {
        // 真正有播放进度才算“加载成功”。仅 LoadedMedia/PlayingState 不足以
        // 证明解码正常（坏文件也可能先进入这些状态再报错），会破坏连续失败计数。
        if (position > 0)
            m_consecutiveFailures = 0;
        if (m_position == position)
            return;
        m_position = position;
        emit positionChanged();
    });

    connect(&m_player, &QMediaPlayer::durationChanged, this, [this](qint64 duration) {
        if (m_duration == duration)
            return;
        m_duration = duration;
        emit durationChanged();
        // 把时长回填到 model，M3 的脚栏“总时长”才能显示真实值。
        if (m_currentIndex >= 0)
            m_playlist->setDuration(m_currentIndex, duration);
    });

    connect(&m_player, &QMediaPlayer::seekableChanged, this, [this](bool seekable) {
        if (m_seekable == seekable)
            return;
        m_seekable = seekable;
        emit seekableChanged();
    });

    connect(&m_player, &QMediaPlayer::playbackStateChanged, this,
            [this](QMediaPlayer::PlaybackState state) {
                const bool playing = state == QMediaPlayer::PlayingState;
                if (m_playing == playing)
                    return;
                m_playing = playing;
                emit playingChanged();
            });

    connect(&m_player, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus status) {
                switch (status) {
                case QMediaPlayer::LoadingMedia:
                case QMediaPlayer::BufferingMedia:
                case QMediaPlayer::StalledMedia:
                    setLoading(true);
                    break;
                case QMediaPlayer::LoadedMedia:
                case QMediaPlayer::BufferedMedia:
                case QMediaPlayer::EndOfMedia:
                case QMediaPlayer::InvalidMedia:
                case QMediaPlayer::NoMedia:
                    setLoading(false);
                    break;
                default:
                    break;
                }
                if (status == QMediaPlayer::EndOfMedia)
                    handleEndOfMedia();
            });

    connect(&m_player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error error, const QString &message) {
                if (error == QMediaPlayer::NoError)
                    return;
                handlePlaybackError(message);
            });

    connect(&m_player, &QMediaPlayer::metaDataChanged, this, &PlayerController::applyMetaData);

    // 歌单删除当前曲时必须有明确语义：停止播放，选中“顶上来”的那一首（暂停），
    // 不自动播放，避免删歌后突然出声。删除当前曲之前的行只修正下标。
    connect(m_playlist, &QAbstractItemModel::rowsRemoved, this,
            [this](const QModelIndex &, int first, int last) {
                const int newCount = m_playlist->count();
                if (newCount == 0) {
                    m_player.stop();
                    setLoading(false);
                    setCoverImage(QImage());
                    setCurrentIndexInternal(-1);
                    m_position = 0;
                    emit positionChanged();
                    m_duration = 0;
                    emit durationChanged();
                    setMetadata(QString(), QString(), QString());
                    return;
                }

                if (m_currentIndex >= first && m_currentIndex <= last) {
                    m_player.stop();
                    setLoading(false);
                    setCoverImage(QImage());
                    setCurrentIndexInternal(qMin(first, newCount - 1));
                    m_position = 0;
                    emit positionChanged();
                    m_duration = m_playlist->durationAt(m_currentIndex);
                    emit durationChanged();
                    updateFallbackMetadata();
                    // 只装载不 play：保持暂停态。
                    m_player.setSource(m_playlist->urlAt(m_currentIndex));
                } else if (m_currentIndex > last) {
                    setCurrentIndexInternal(m_currentIndex - (last - first + 1));
                }
            });

    connect(m_playlist, &QAbstractItemModel::rowsMoved, this,
            [this](const QModelIndex &, int start, int end, const QModelIndex &, int destinationRow) {
                if (m_currentIndex < 0)
                    return;

                const int movedCount = end - start + 1;
                int newIndex = m_currentIndex;
                if (m_currentIndex >= start && m_currentIndex <= end) {
                    newIndex = destinationRow > start ? destinationRow - movedCount : destinationRow;
                } else if (m_currentIndex < start && destinationRow <= m_currentIndex) {
                    newIndex += movedCount;
                } else if (m_currentIndex > end && destinationRow > m_currentIndex) {
                    newIndex -= movedCount;
                }
                setCurrentIndexInternal(newIndex);
            });
}

PlayerController *PlayerController::instance()
{
    // 为什么不是普通的函数内 static：valleyPlayer_core 是 STATIC 库，同时被
    // app 和共享 QML plugin 链接，函数内 static 会在两个 DSO 各有一份，
    // main 与 QML 会看到两个不同的“单例”（playlist/播放状态不互通）。
    // 把指针挂到 QCoreApplication 的动态属性上，保证同一进程只创建一个。
    static const char *kInstanceKey = "_valleyPlayerController";
    QCoreApplication *app = QCoreApplication::instance();

    if (app) {
        const QVariant stored = app->property(kInstanceKey);
        if (stored.isValid()) {
            // 该属性只由本类写入，类型是确定的；不用 qobject_cast，避免
            // 静态库在两个 DSO 里产生两套 metaobject 导致 cast 失败。
            return static_cast<PlayerController *>(stored.value<QObject *>());
        }
    }

    auto *controller = new PlayerController;
    if (app)
        app->setProperty(kInstanceKey, QVariant::fromValue<QObject *>(controller));
    return controller;
}

PlayerController *PlayerController::create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
{
    PlayerController *controller = instance();

    // 任何 import ValleyPlayer 的引擎（app、qmltestrunner、截图工具）都会在
    // 单例创建时拿到 cover provider，不需要每个入口重复注册，也不依赖
    // context property。引擎负责 delete provider。
    if (qmlEngine)
        qmlEngine->addImageProvider(QStringLiteral("cover"), new CoverProvider);

    if (jsEngine)
        jsEngine->setObjectOwnership(controller, QJSEngine::CppOwnership);
    return controller;
}

void PlayerController::playIndex(int index)
{
    m_shuffleHistory.clear();
    if (index < 0 || index >= m_playlist->count()) {
        stop();
        return;
    }
    startTrack(index, false);
}

void PlayerController::toggle()
{
    if (m_playlist->count() == 0)
        return;

    if (m_currentIndex < 0 || m_currentIndex >= m_playlist->count()) {
        playIndex(0);
        return;
    }

    if (m_playing) {
        m_player.pause();
        return;
    }

    if (!m_errorString.isEmpty()) {
        m_errorString.clear();
        emit errorChanged();
    }
    m_consecutiveFailures = 0;

    if (m_player.source().isEmpty()) {
        startTrack(m_currentIndex, false);
        return;
    }

    // 播到结尾后按停，再按播放应从 0 开始而不是立刻再次结束。
    if (m_duration > 0 && m_position >= m_duration - 100)
        m_player.setPosition(0);
    m_player.play();
}

void PlayerController::next()
{
    if (m_playlist->count() == 0)
        return;
    if (m_currentIndex < 0 || m_currentIndex >= m_playlist->count()) {
        playIndex(0);
        return;
    }

    if (!m_errorString.isEmpty()) {
        m_errorString.clear();
        emit errorChanged();
    }
    m_consecutiveFailures = 0;

    const int next = nextIndexForMode(true);
    if (next >= 0)
        startTrack(next, false);
    else
        stop();
}

void PlayerController::previous()
{
    if (m_playlist->count() == 0)
        return;
    if (m_currentIndex < 0 || m_currentIndex >= m_playlist->count()) {
        playIndex(0);
        return;
    }

    if (!m_errorString.isEmpty()) {
        m_errorString.clear();
        emit errorChanged();
    }
    m_consecutiveFailures = 0;

    const int previous = previousIndexForMode();
    if (previous >= 0) {
        startTrack(previous, false);
    } else if (m_loopMode != Shuffle) {
        // 顺序播放第一首之前与 next 对称地停止；Shuffle 无历史时保持当前曲。
        stop();
    }
}

void PlayerController::seek(qint64 position)
{
    if (!m_player.isSeekable() || m_duration <= 0)
        return;

    const qint64 target = qBound<qint64>(0, position, m_duration);
    m_player.setPosition(target);
    if (m_position != target) {
        m_position = target;
        emit positionChanged();
    }
}

void PlayerController::cycleLoopMode()
{
    setLoopMode(static_cast<LoopMode>((int(m_loopMode) + 1) % 4));
}

QUrl PlayerController::currentUrl() const
{
    return m_playlist->urlAt(m_currentIndex);
}

bool PlayerController::isFavorite(const QUrl &url) const
{
    const QString key = favoriteKey(url);
    return !key.isEmpty() && m_favorites.contains(key);
}

bool PlayerController::toggleFavorite(const QUrl &url)
{
    const QString key = favoriteKey(url);
    if (key.isEmpty())
        return false;

    const bool nowFavorite = !m_favorites.contains(key);
    if (nowFavorite)
        m_favorites.append(key);
    else
        m_favorites.removeAll(key);

    m_settings.setValue(kFavoritesKey, m_favorites);
    m_settings.sync();
    emit favoritesChanged();
    return nowFavorite;
}

void PlayerController::restorePausedTrack()
{
    const int count = m_playlist->count();
    if (count == 0) {
        setCurrentIndexInternal(-1);
        setMetadata(QString(), QString(), QString());
        return;
    }

    int index = m_playlist->savedCurrentIndex();
    if (index < 0 || index >= count)
        index = 0;

    if (!m_errorString.isEmpty()) {
        m_errorString.clear();
        emit errorChanged();
    }
    m_consecutiveFailures = 0;
    m_shuffleHistory.clear();

    setCurrentIndexInternal(index);
    m_position = 0;
    emit positionChanged();
    m_duration = m_playlist->durationAt(index);
    emit durationChanged();
    updateFallbackMetadata();

    // 只设 source，不 play：恢复后的正确状态是“选中并暂停”。
    setCoverImage(QImage());
    setLoading(true);
    m_player.setSource(m_playlist->urlAt(index));
}

void PlayerController::stop()
{
    m_player.stop();
    setLoading(false);
    m_consecutiveFailures = 0;
    if (m_position != 0) {
        m_position = 0;
        emit positionChanged();
    }
}

void PlayerController::setVolume(double volume)
{
    const double clamped = qBound(0.0, volume, 1.0);
    if (qAbs(m_volume - clamped) < 0.0001)
        return;

    m_volume = clamped;
    m_audio.setVolume(m_volume);
    emit volumeChanged();

    m_settings.setValue(kVolumeKey, m_volume);
    m_settings.sync();
}

void PlayerController::setMuted(bool muted)
{
    if (m_muted == muted)
        return;

    m_muted = muted;
    m_audio.setMuted(m_muted);
    emit mutedChanged();

    m_settings.setValue(kMutedKey, m_muted);
    m_settings.sync();
}

void PlayerController::setLoopMode(LoopMode mode)
{
    const int value = int(mode);
    if (value < int(Sequential) || value > int(Shuffle) || m_loopMode == mode)
        return;

    m_loopMode = mode;
    m_shuffleHistory.clear();
    emit loopModeChanged();

    m_settings.setValue(kLoopModeKey, value);
    m_settings.sync();
}

QString PlayerController::loopModeName() const
{
    switch (m_loopMode) {
    case Sequential:
        return tr("顺序播放");
    case RepeatList:
        return tr("列表循环");
    case RepeatOne:
        return tr("单曲循环");
    case Shuffle:
        return tr("随机播放");
    }
    return QString();
}

LoopPolicy::LoopMode PlayerController::policyMode() const
{
    // controller 的 Q_ENUM 与 LoopPolicy 的纯函数枚举数值严格对应。
    static_assert(int(Sequential) == int(LoopPolicy::LoopMode::Sequential));
    static_assert(int(RepeatList) == int(LoopPolicy::LoopMode::RepeatList));
    static_assert(int(RepeatOne) == int(LoopPolicy::LoopMode::RepeatOne));
    static_assert(int(Shuffle) == int(LoopPolicy::LoopMode::Shuffle));
    return static_cast<LoopPolicy::LoopMode>(m_loopMode);
}

int PlayerController::randomShuffleIndex() const
{
    const int count = m_playlist->count();
    if (count <= 0)
        return -1;
    if (count == 1)
        return 0;
    if (m_currentIndex < 0 || m_currentIndex >= count)
        return QRandomGenerator::global()->bounded(count);

    // 在 count-1 个候选中取一个，跳过当前曲。
    int candidate = QRandomGenerator::global()->bounded(count - 1);
    if (candidate >= m_currentIndex)
        ++candidate;
    return candidate;
}

int PlayerController::nextIndexForMode(bool recordShuffleHistory)
{
    if (m_playlist->count() == 0)
        return -1;

    if (m_loopMode == Shuffle) {
        const int index = randomShuffleIndex();
        if (index >= 0 && recordShuffleHistory)
            m_shuffleHistory.append(m_currentIndex);
        return index;
    }

    return LoopPolicy::nextIndex(policyMode(), m_currentIndex, m_playlist->count());
}

int PlayerController::previousIndexForMode()
{
    if (m_loopMode == Shuffle) {
        // 回退栈里可能残留已删除的行；跳过无效项，直到找到仍存在的曲目。
        while (!m_shuffleHistory.isEmpty()) {
            const int index = m_shuffleHistory.takeLast();
            if (index >= 0 && index < m_playlist->count())
                return index;
        }
        return -1;
    }

    return LoopPolicy::previousIndex(policyMode(), m_currentIndex, m_playlist->count());
}

void PlayerController::startTrack(int index, bool automatic)
{
    if (index < 0 || index >= m_playlist->count()) {
        stop();
        return;
    }

    if (!automatic) {
        // 用户主动点播/切歌才清错误位；错误后自动跳下一首时保留 errorString
        // 让 Toast 有机会展示，也便于集成测试断言。
        if (!m_errorString.isEmpty()) {
            m_errorString.clear();
            emit errorChanged();
        }
        m_consecutiveFailures = 0;
    }

    setCurrentIndexInternal(index);
    m_position = 0;
    emit positionChanged();
    m_duration = m_playlist->durationAt(index);
    emit durationChanged();
    updateFallbackMetadata();

    // 先进入 loading，mediaStatusChanged(LoadingMedia) 只是确认；APE 首开
    // 需要 FFmpeg 建索引十几秒，QML 必须从此刻就显示加载态，而不是等状态信号。
    setCoverImage(QImage());
    setLoading(true);
    m_player.setSource(m_playlist->urlAt(index));
    m_player.play();
}

void PlayerController::handleEndOfMedia()
{
    if (m_handlingEndOfMedia)
        return;
    m_handlingEndOfMedia = true;

    if (m_playlist->count() == 0) {
        stop();
        m_handlingEndOfMedia = false;
        return;
    }

    if (m_loopMode == RepeatOne) {
        m_player.setPosition(0);
        m_player.play();
        m_handlingEndOfMedia = false;
        return;
    }

    const int next = nextIndexForMode(true);
    if (next >= 0)
        startTrack(next, true);
    else
        stop();

    m_handlingEndOfMedia = false;
}

void PlayerController::handlePlaybackError(const QString &message)
{
    setLoading(false);
    ++m_consecutiveFailures;
    const QString backendMessage = message.trimmed();
    // 后端（FFmpeg）给的是英文原文；界面只展示中文摘要，原文仅作为“播放失败：”
    // 的补充，避免用户看到裸的 “Could not open file”。
    const QString baseMessage = backendMessage.isEmpty()
        ? tr("播放失败")
        : tr("播放失败：%1").arg(backendMessage);

    if (m_consecutiveFailures >= 3) {
        // 防止旧代码那种“坏文件死循环”：连续三首失败后停住并保留错误位。
        // 这里不再拼接 backendMessage，避免中文提示后面跟一长串英文。
        m_errorString = tr("连续播放失败，已停止");
        emit errorChanged();
        m_player.stop();
        return;
    }

    m_errorString = baseMessage;
    emit errorChanged();

    if (m_playlist->count() == 0) {
        m_player.stop();
        return;
    }

    const int next = nextIndexForMode(true);
    if (next >= 0)
        startTrack(next, true);
    else
        m_player.stop();
}

void PlayerController::setCurrentIndexInternal(int index)
{
    // 即使下标没变也同步 savedCurrentIndex：清空歌单时 current 可能已经是 -1，
    // 但 model 里仍残留上次的下标，需要写回 -1 才能让下次启动不选幽灵曲目。
    m_playlist->setSavedCurrentIndex(index);

    if (m_currentIndex == index)
        return;

    m_currentIndex = index;
    emit currentIndexChanged();
}

void PlayerController::setMetadata(const QString &title, const QString &artist, const QString &album)
{
    if (m_title != title) {
        m_title = title;
        emit titleChanged();
    }
    if (m_artist != artist) {
        m_artist = artist;
        emit artistChanged();
    }
    if (m_album != album) {
        m_album = album;
        emit albumChanged();
    }
}

void PlayerController::setCoverImage(const QImage &cover)
{
    if (m_coverImage == cover)
        return;
    m_coverImage = cover;
    emit coverChanged();
}

void PlayerController::setLoading(bool loading)
{
    if (m_loading == loading)
        return;
    m_loading = loading;
    emit loadingChanged();
}

void PlayerController::updateFallbackMetadata()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_playlist->count()) {
        setMetadata(QString(), QString(), QString());
        return;
    }

    setMetadata(m_playlist->titleAt(m_currentIndex), m_playlist->artistAt(m_currentIndex), QString());
}

void PlayerController::applyMetaData()
{
    const QMediaMetaData metadata = m_player.metaData();

    QString title = metadata.value(QMediaMetaData::Title).toString().trimmed();
    QString artist = metadata.value(QMediaMetaData::Author).toString().trimmed();
    if (artist.isEmpty())
        artist = metadata.value(QMediaMetaData::ContributingArtist).toString().trimmed();
    QString album = metadata.value(QMediaMetaData::AlbumTitle).toString().trimmed();
    if (album.isEmpty())
        album = metadata.value(QMediaMetaData::AlbumArtist).toString().trimmed();

    // 本地 wav/部分文件没有 tag：回退到 PlaylistModel 的文件名解析结果。
    if (title.isEmpty() && m_currentIndex >= 0)
        title = m_playlist->titleAt(m_currentIndex);
    if (artist.isEmpty() && m_currentIndex >= 0)
        artist = m_playlist->artistAt(m_currentIndex);

    setMetadata(title, artist, album);

    // 封面优先内嵌 CoverArtImage（大图），缺失时回退 ThumbnailImage；
    // 两者都没有就返回空 QImage，让 CoverZone 显示 app.svg 占位。
    QImage cover;
    const QVariant coverVariant = metadata.value(QMediaMetaData::CoverArtImage);
    if (coverVariant.canConvert<QImage>())
        cover = coverVariant.value<QImage>();
    if (cover.isNull()) {
        // Qt 6.12 把 ThumbnailImage 标记为 deprecated，但方案要求它作为
        // CoverArtImage 的 fallback；局部关闭 deprecation 警告，保留行为。
        QT_WARNING_PUSH
        QT_WARNING_DISABLE_DEPRECATED
        const QVariant thumbnailVariant = metadata.value(QMediaMetaData::ThumbnailImage);
        if (thumbnailVariant.canConvert<QImage>())
            cover = thumbnailVariant.value<QImage>();
        QT_WARNING_POP
    }
    setCoverImage(cover);
}