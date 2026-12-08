#include "playercontroller.h"

#include "coverprovider.h"
#include "nameparser.h"
#include "looppolicy.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMediaMetaData>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QStringList>
#include <QVariant>
#include <QDebug>

namespace {

LoopPolicy::Mode policyMode(int mode)
{
    switch (mode) {
    case PlayerController::Sequential:
        return LoopPolicy::Mode::Sequential;
    case PlayerController::RepeatOnce:
        return LoopPolicy::Mode::RepeatOnce;
    case PlayerController::Shuffle:
        return LoopPolicy::Mode::Shuffle;
    case PlayerController::LoopAll:
    default:
        return LoopPolicy::Mode::LoopAll;
    }
}

} // namespace

PlayerController::PlayerController(QObject *parent)
    : QObject(parent)
    , m_player(new QMediaPlayer(this))
    , m_audioOutput(new QAudioOutput(this))
    , m_playlist(new PlaylistModel(this))
{
    // 静态库里的资源对象默认可能被链接器丢弃；显式初始化一次。
    Q_INIT_RESOURCE(img);
    Q_INIT_RESOURCE(controls_conf);

    m_player->setAudioOutput(m_audioOutput);
    m_audioOutput->setVolume(0.7f);

    m_indexSaveTimer.setSingleShot(true);
    m_indexSaveTimer.setInterval(250);
    connect(&m_indexSaveTimer, &QTimer::timeout, this, [this]() {
        if (!m_loading)
            m_settings.saveCurrentIndex(m_currentIndex);
    });

    connect(m_player, &QMediaPlayer::positionChanged, this, &PlayerController::positionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &PlayerController::durationChanged);
    connect(m_player, &QMediaPlayer::metaDataChanged, this, &PlayerController::refreshCurrentMetadata);
    connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this]() {
        if (m_player->playbackState() == QMediaPlayer::PlayingState)
            m_skipAttempts = 0;
        emit playingChanged();
    });
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia) {
            handleEndOfMedia();
        } else if (status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) {
            if (m_currentIndex >= 0) {
                m_playlist->refreshAvailability(m_currentIndex);
                if (m_playlist->availabilityAt(m_currentIndex) == PlaylistModel::Unplayable)
                    m_playlist->setAvailability(m_currentIndex, PlaylistModel::Available);
            }
            refreshCurrentMetadata();
        }
    });
    connect(m_player, &QMediaPlayer::errorOccurred, this, &PlayerController::handleMediaError);
    connect(m_audioOutput, &QAudioOutput::volumeChanged, this, [this]() {
        emit volumeChanged();
        if (!m_loading)
            savePlayback();
    });
    connect(m_audioOutput, &QAudioOutput::mutedChanged, this, [this]() {
        emit mutedChanged();
        if (!m_loading)
            savePlayback();
    });

    connect(this, &PlayerController::currentIndexChanged, this, &PlayerController::scheduleIndexSave);
    connect(this, &PlayerController::currentIndexChanged, this, &PlayerController::currentFavoriteChanged);
    connect(qApp, &QCoreApplication::aboutToQuit, this, &PlayerController::saveAll);

    loadState();
}

PlayerController *PlayerController::instance()
{
    // core 是静态库，函数内 static 在 app 和 QML plugin 两个 DSO 里可能各一份。
    // 挂到 QCoreApplication 动态属性上，保证同一进程只有一个 controller。
    static const char *kInstanceKey = "_valleyPlayerController";
    QCoreApplication *app = QCoreApplication::instance();

    if (app) {
        const QVariant stored = app->property(kInstanceKey);
        if (stored.isValid())
            return static_cast<PlayerController *>(stored.value<QObject *>());
    }

    auto *controller = new PlayerController;
    if (app)
        app->setProperty(kInstanceKey, QVariant::fromValue<QObject *>(controller));
    return controller;
}

PlayerController *PlayerController::create(QQmlEngine *qmlEngine, QJSEngine *jsEngine)
{
    PlayerController *controller = instance();

    // 每个导入 ValleyPlayer 的引擎都拿到封面 provider；引擎负责 delete。
    if (qmlEngine)
        qmlEngine->addImageProvider(QStringLiteral("cover"), new CoverProvider);

    if (jsEngine)
        jsEngine->setObjectOwnership(controller, QJSEngine::CppOwnership);
    return controller;
}

qint64 PlayerController::position() const
{
    if (m_currentIndex < 0 || m_playlist->availabilityAt(m_currentIndex) != PlaylistModel::Available)
        return 0;
    return m_player->position();
}

qint64 PlayerController::duration() const
{
    if (m_currentIndex < 0 || m_playlist->availabilityAt(m_currentIndex) != PlaylistModel::Available)
        return 0;
    return m_player->duration();
}

QString PlayerController::positionText() const { return formatTime(position()); }
QString PlayerController::durationText() const { return formatTime(duration()); }

bool PlayerController::isPlaying() const
{
    return m_player->playbackState() == QMediaPlayer::PlayingState;
}

float PlayerController::volume() const { return m_audioOutput->volume(); }
bool PlayerController::isMuted() const { return m_audioOutput->isMuted(); }

QString PlayerController::title() const
{
    if (m_currentIndex < 0)
        return {};
    if (m_playlist->availabilityAt(m_currentIndex) != PlaylistModel::Available)
        return m_playlist->titleAt(m_currentIndex);

    const QString tagTitle = m_player->metaData().value(QMediaMetaData::Title).toString();
    return tagTitle.isEmpty() ? NameParser::displayTitle(m_player->source()) : tagTitle;
}

QString PlayerController::artist() const
{
    const QMediaMetaData md = m_player->metaData();
    for (auto key : { QMediaMetaData::Author, QMediaMetaData::ContributingArtist,
                      QMediaMetaData::AlbumArtist }) {
        const QString value = md.stringValue(key);
        if (!value.isEmpty())
            return value;
    }
    return {};
}

QString PlayerController::album() const
{
    return m_player->metaData().stringValue(QMediaMetaData::AlbumTitle);
}

QString PlayerController::subtitle() const
{
    const QString a = artist();
    const QString al = album();
    if (a.isEmpty())
        return al;
    if (al.isEmpty())
        return a;
    return a + QStringLiteral(" - ") + al;
}

QString PlayerController::coverSource() const
{
    if (m_coverImage.isNull())
        return {};
    return QStringLiteral("image://cover/%1").arg(m_coverRevision);
}

bool PlayerController::currentFavorite() const
{
    return m_currentIndex >= 0 && m_currentIndex < m_playlist->count()
        && m_favorites.contains(favoriteKey(m_playlist->urlAt(m_currentIndex)));
}

QUrl PlayerController::musicFolder() const
{
    const QStringList paths = QStandardPaths::standardLocations(QStandardPaths::MusicLocation);
    return QUrl::fromLocalFile(paths.isEmpty() ? QDir::homePath() : paths.first());
}

void PlayerController::setVolume(float volume)
{
    const float bounded = qBound(0.0f, volume, 1.0f);
    if (bounded > 0.001f)
        m_lastAudibleVolume = bounded;

    m_audioOutput->setVolume(bounded);
    if (bounded > 0.001f && m_audioOutput->isMuted())
        m_audioOutput->setMuted(false);
}

void PlayerController::setMuted(bool muted)
{
    if (muted == m_audioOutput->isMuted())
        return;

    if (!muted && volume() <= 0.001f)
        m_audioOutput->setVolume(m_lastAudibleVolume > 0.001f ? m_lastAudibleVolume : 0.7f);

    m_audioOutput->setMuted(muted);
}

void PlayerController::toggleMute()
{
    const bool effectivelyMuted = isMuted() || volume() <= 0.001f;
    setMuted(!effectivelyMuted);
}

void PlayerController::setPlaybackMode(int mode)
{
    if (mode < RepeatOnce || mode > Shuffle)
        mode = LoopAll;
    if (mode == m_playbackMode)
        return;

    m_playbackMode = mode;
    emit playbackModeChanged();
    if (!m_loading)
        savePlayback();
}

void PlayerController::cyclePlaybackMode()
{
    setPlaybackMode(m_playbackMode == Shuffle ? RepeatOnce : m_playbackMode + 1);
}

void PlayerController::play()
{
    if (m_playlist->count() == 0) {
        setError(tr("播放列表为空"));
        return;
    }

    m_wantPlay = true;
    m_skipAttempts = 0;

    if (m_currentIndex < 0) {
        const int first = m_playlist->nextPlayable(-1, 1, true);
        if (first < 0) {
            setError(tr("没有可播放的歌曲"));
            stop();
            return;
        }
        setCurrentIndex(first);
    } else if (m_playlist->refreshAvailability(m_currentIndex) != PlaylistModel::Available) {
        const int next = m_playlist->nextPlayable(m_currentIndex, 1, true);
        if (next < 0) {
            setError(tr("当前歌曲不可播放，且没有其他可用歌曲"));
            stop();
            return;
        }
        setCurrentIndex(next);
    }

    if (m_player->source().isEmpty() && m_currentIndex >= 0)
        m_player->setSource(m_playlist->urlAt(m_currentIndex));

    m_player->play();
}

void PlayerController::pause()
{
    m_wantPlay = false;
    m_player->pause();
}

void PlayerController::togglePlay()
{
    if (isPlaying())
        pause();
    else
        play();
}

void PlayerController::stop()
{
    m_wantPlay = false;
    m_player->stop();
}

void PlayerController::seek(qint64 ms)
{
    if (m_currentIndex < 0 || m_playlist->availabilityAt(m_currentIndex) != PlaylistModel::Available)
        return;
    m_player->setPosition(qMax<qint64>(0, ms));
}

void PlayerController::playAt(int index)
{
    if (index < 0 || index >= m_playlist->count())
        return;

    const auto availability = m_playlist->refreshAvailability(index);

    if (index == m_currentIndex && availability == PlaylistModel::Available) {
        if (m_player->source().isEmpty())
            m_player->setSource(m_playlist->urlAt(index));
        if (isPlaying()) {
            pause();
        } else {
            m_wantPlay = true;
            m_player->play();
        }
        return;
    }

    setCurrentIndex(index);
    if (availability != PlaylistModel::Available) {
        m_wantPlay = true;
        const int next = m_playlist->nextPlayable(index, 1, true);
        if (next < 0) {
            setError(tr("没有可播放的歌曲"));
            stop();
            return;
        }
        setCurrentIndex(next);
    }

    m_wantPlay = true;
    m_player->play();
}

void PlayerController::setCurrentIndex(int index)
{
    if (index < 0 || index >= m_playlist->count())
        return;

    const auto availability = m_playlist->refreshAvailability(index);
    if (index == m_currentIndex) {
        if (availability == PlaylistModel::Available && m_player->source().isEmpty())
            m_player->setSource(m_playlist->urlAt(index));
        return;
    }

    m_currentIndex = index;
    if (availability == PlaylistModel::Available)
        m_player->setSource(m_playlist->urlAt(index));
    else
        m_player->setSource(QUrl());

    // 切歌时先清掉上一首的封面，等 metadata 到达后再通过 provider 提供。
    m_coverImage = QImage();
    ++m_coverRevision;

    emit currentIndexChanged();
    emit metaDataChanged();
    emit durationChanged();
    scheduleIndexSave();
}

void PlayerController::next()
{
    const int count = m_playlist->count();
    if (count == 0)
        return;

    const int index = nextPlayableForMode(m_currentIndex, 1, true);
    if (index < 0) {
        setError(tr("没有可播放的歌曲"));
        stop();
        return;
    }

    setCurrentIndex(index);
    m_wantPlay = true;
    m_player->play();
}

void PlayerController::previous()
{
    const int count = m_playlist->count();
    if (count == 0)
        return;

    const int index = nextPlayableForMode(m_currentIndex, -1, true);
    if (index < 0) {
        setError(tr("没有可播放的歌曲"));
        stop();
        return;
    }

    setCurrentIndex(index);
    m_wantPlay = true;
    m_player->play();
}

int PlayerController::nextPlayableForMode(int from, int direction, bool manual) const
{
    if (m_playlist->count() == 0)
        return -1;

    if (m_playbackMode == Shuffle)
        return randomPlayableIndex(from);

    const auto mode = policyMode(m_playbackMode);
    const int candidate = direction >= 0
        ? LoopPolicy::nextIndex(mode, from, m_playlist->count(), manual)
        : LoopPolicy::previousIndex(mode, from, m_playlist->count(), manual);

    if (candidate < 0)
        return -1;
    if (m_playlist->availabilityAt(candidate) == PlaylistModel::Available)
        return candidate;

    const bool wrap = manual || m_playbackMode == LoopAll || m_playbackMode == RepeatOnce;
    return m_playlist->nextPlayable(candidate - (direction >= 0 ? 1 : -1),
                                    direction, wrap);
}

int PlayerController::randomPlayableIndex(int exclude) const
{
    const QList<int> candidates = m_playlist->playableIndices();
    if (candidates.isEmpty())
        return -1;
    if (candidates.size() == 1)
        return candidates.first();

    for (int attempt = 0; attempt < 12; ++attempt) {
        const int index = candidates.at(QRandomGenerator::global()->bounded(candidates.size()));
        if (index != exclude)
            return index;
    }
    // 极端情况下随机连续命中当前曲：取候选里第一个不同的。
    for (int index : candidates) {
        if (index != exclude)
            return index;
    }
    return candidates.first();
}

void PlayerController::addFiles(const QList<QUrl> &urls)
{
    const int first = m_playlist->addUrls(urls);

    // 加歌不自动播放；如果还没有当前曲，选中第一首只是为了显示信息。
    if (m_currentIndex < 0 && m_playlist->count() > 0)
        setCurrentIndex(0);

    if (first >= 0)
        savePlaylist();
}

void PlayerController::removeAt(int index)
{
    if (index < 0 || index >= m_playlist->count())
        return;

    const bool wasPlaying = isPlaying();
    const bool removingCurrent = (index == m_currentIndex);
    m_playlist->removeAt(index);

    if (m_playlist->count() == 0) {
        clearCurrentTrack();
        savePlaylist();
        return;
    }

    if (removingCurrent) {
        int next = qMin(index, m_playlist->count() - 1);
        if (m_playlist->availabilityAt(next) != PlaylistModel::Available)
            next = m_playlist->nextPlayable(next - 1, 1, true);
        if (next < 0)
            next = qMin(index, m_playlist->count() - 1);
        setCurrentIndex(next);
        if (wasPlaying && m_playlist->availabilityAt(next) == PlaylistModel::Available) {
            m_wantPlay = true;
            m_player->play();
        } else {
            m_wantPlay = false;
        }
    } else if (index < m_currentIndex) {
        --m_currentIndex;
        emit currentIndexChanged();
    }

    savePlaylist();
}

void PlayerController::clearPlaylist()
{
    m_player->stop();
    m_wantPlay = false;
    m_playlist->clear();
    clearCurrentTrack();
    savePlaylist();
}

void PlayerController::clearCurrentTrack()
{
    m_player->stop();
    m_player->setSource(QUrl());
    m_currentIndex = -1;
    m_wantPlay = false;
    m_skipAttempts = 0;

    m_coverImage = QImage();
    ++m_coverRevision;

    emit currentIndexChanged();
    emit metaDataChanged();
    emit durationChanged();
    emit positionChanged();
    emit currentFavoriteChanged();
    clearError();
}

void PlayerController::handleEndOfMedia()
{
    const int count = m_playlist->count();
    if (count == 0) {
        stop();
        return;
    }

    const bool currentPlayable =
        m_playlist->availabilityAt(m_currentIndex) == PlaylistModel::Available;

    if (m_playbackMode == RepeatOnce && currentPlayable) {
        m_player->setPosition(0);
        m_player->play();
        return;
    }

    int next = -1;
    switch (m_playbackMode) {
    case Sequential:
        next = m_playlist->nextPlayable(m_currentIndex, 1, false);
        break;
    case LoopAll:
    case RepeatOnce:
        next = m_playlist->nextPlayable(m_currentIndex, 1, true);
        break;
    case Shuffle:
        next = randomPlayableIndex(m_currentIndex);
        break;
    }

    if (next < 0) {
        stop();
        return;
    }

    setCurrentIndex(next);
    m_wantPlay = true;
    m_player->play();
}

void PlayerController::handleMediaError(QMediaPlayer::Error error, const QString &message)
{
    Q_UNUSED(error)

    // clearCurrentTrack()/stop() 可能让后端异步报“Immediate exit requested”；
    // 没有当前曲目时不要把它当成用户可见错误。
    if (m_currentIndex < 0 || m_player->source().isEmpty())
        return;

    const QString source = (m_currentIndex >= 0 && m_currentIndex < m_playlist->count())
        ? m_playlist->urlAt(m_currentIndex).toString()
        : QStringLiteral("<no source>");

    if (m_currentIndex >= 0)
        m_playlist->setAvailability(m_currentIndex, PlaylistModel::Unplayable);

    setError(message.isEmpty() ? tr("无法播放：%1").arg(source)
                               : tr("无法播放：%1 - %2").arg(source, message));
    qWarning().noquote() << "Playback error:" << source << message;
    m_player->stop();

    // 启动恢复/用户暂停时只标记，不自动跳；避免打开播放器就批量“清理”。
    if (!m_wantPlay)
        return;

    if (!advanceAfterError()) {
        m_wantPlay = false;
        m_player->stop();
    }
}

bool PlayerController::advanceAfterError()
{
    const int count = m_playlist->count();
    if (count == 0)
        return false;

    ++m_skipAttempts;
    if (m_skipAttempts > count)
        return false;

    int next = -1;
    switch (m_playbackMode) {
    case Sequential:
        next = m_playlist->nextPlayable(m_currentIndex, 1, false);
        break;
    case Shuffle:
        next = randomPlayableIndex(m_currentIndex);
        break;
    case LoopAll:
    case RepeatOnce:
        next = m_playlist->nextPlayable(m_currentIndex, 1, true);
        break;
    }

    if (next < 0)
        return false;

    setCurrentIndex(next);
    m_player->play();
    return true;
}

void PlayerController::refreshCurrentMetadata()
{
    refreshCover();
    emit metaDataChanged();
}

void PlayerController::refreshCover()
{
    const QImage cover = m_player->metaData().value(QMediaMetaData::CoverArtImage).value<QImage>();
    if (cover == m_coverImage)
        return;
    m_coverImage = cover;
    ++m_coverRevision;
}

void PlayerController::toggleFavorite()
{
    if (m_currentIndex < 0 || m_currentIndex >= m_playlist->count())
        return;

    const QString key = favoriteKey(m_playlist->urlAt(m_currentIndex));
    if (m_favorites.contains(key))
        m_favorites.remove(key);
    else
        m_favorites.insert(key);

    saveFavorites();
    emit currentFavoriteChanged();
}

void PlayerController::scheduleIndexSave()
{
    if (m_loading)
        return;
    m_indexSaveTimer.start();
}

void PlayerController::savePlaylist()
{
    if (m_loading)
        return;

    QStringList urls;
    urls.reserve(m_playlist->count());
    for (int i = 0; i < m_playlist->count(); ++i)
        urls.append(m_playlist->urlAt(i).toString());
    m_settings.savePlaylist(urls, m_currentIndex);
}

void PlayerController::saveFavorites()
{
    if (m_loading)
        return;

    QStringList favorites = m_favorites.values();
    favorites.sort();
    m_settings.saveFavorites(favorites);
}

void PlayerController::savePlayback()
{
    if (m_loading)
        return;
    m_settings.savePlayback(m_playbackMode, volume(), isMuted());
}

void PlayerController::saveAll()
{
    m_indexSaveTimer.stop();
    savePlaylist();
    saveFavorites();
    savePlayback();
    m_settings.sync();
}

void PlayerController::loadState()
{
    m_loading = true;

    const SettingsStore::Snapshot state = m_settings.load();

    // 收藏是独立于播放列表的持久化集合；重构时这里漏掉过，导致喜欢
    // 状态在重启后丢失，并在退出时被空的 m_favorites 覆盖。
    for (const QString &key : state.favorites) {
        if (!key.isEmpty())
            m_favorites.insert(key);
    }

    QList<QUrl> urls;
    urls.reserve(state.urls.size());
    for (const QString &value : state.urls) {
        const QUrl url(value);
        if (url.isValid())
            urls.append(url);
    }
    m_playlist->addUrls(urls);

    setVolume(static_cast<float>(state.volume));
    setMuted(state.muted);
    setPlaybackMode(state.loopMode);

    if (m_playlist->count() > 0 && state.currentIndex >= 0) {
        const int index = qBound(0, state.currentIndex, m_playlist->count() - 1);
        setCurrentIndex(index);
    }

    m_loading = false;
    emit currentFavoriteChanged();
}

void PlayerController::setError(const QString &message)
{
    if (m_lastError == message)
        return;
    m_lastError = message;
    emit lastErrorChanged();
}

void PlayerController::clearError()
{
    if (m_lastError.isEmpty())
        return;
    m_lastError.clear();
    emit lastErrorChanged();
}

QString PlayerController::formatTime(qint64 ms)
{
    const qint64 totalSeconds = qMax<qint64>(ms, 0) / 1000;
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;

    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2")
        .arg(minutes, 2, 10, QLatin1Char('0'))
        .arg(seconds, 2, 10, QLatin1Char('0'));
}

QString PlayerController::favoriteKey(const QUrl &url)
{
    return url.isLocalFile() ? QDir::cleanPath(url.toLocalFile()) : url.toString();
}