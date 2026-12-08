#include "playercontroller.h"
#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QMediaMetaData>
#include <QRandomGenerator>
#include <QSettings>
#include <QStringList>

PlayerController::PlayerController(QObject *parent)
    : QObject(parent)
    , m_player(new QMediaPlayer(this))
    , m_audioOutput(new QAudioOutput(this))
    , m_playlist(new PlaylistModel(this))
{
    m_player->setAudioOutput(m_audioOutput);   // Qt6：音量在 QAudioOutput 上
    m_audioOutput->setVolume(0.7f);

    connect(m_player, &QMediaPlayer::positionChanged, this, &PlayerController::positionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &PlayerController::durationChanged);
    connect(m_player, &QMediaPlayer::metaDataChanged, this, &PlayerController::metaDataChanged);
    connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this]() { emit playingChanged(); });
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus status) {
        if (status == QMediaPlayer::EndOfMedia)
            handleEndOfMedia();
    });
    connect(m_player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &) {
        emit errorStringChanged();
        handleError();
    });
    connect(m_audioOutput, &QAudioOutput::volumeChanged, this, &PlayerController::volumeChanged);

    // 离散状态变化即时落盘；音量拖动频繁，只在退出时随全量保存
    connect(this, &PlayerController::currentIndexChanged, this, &PlayerController::saveState);
    connect(this, &PlayerController::playbackModeChanged, this, &PlayerController::saveState);
    connect(this, &PlayerController::currentIndexChanged, this, &PlayerController::currentFavoriteChanged);
    connect(qApp, &QCoreApplication::aboutToQuit, this, &PlayerController::saveState);

    loadState();
}

PlaylistModel *PlayerController::playlist() const { return m_playlist; }
int PlayerController::currentIndex() const { return m_currentIndex; }
qint64 PlayerController::position() const { return m_player->position(); }
qint64 PlayerController::duration() const { return m_player->duration(); }
QString PlayerController::positionText() const { return formatTime(position()); }
QString PlayerController::durationText() const { return formatTime(duration()); }
bool PlayerController::isPlaying() const { return m_player->playbackState() == QMediaPlayer::PlayingState; }
float PlayerController::volume() const { return m_audioOutput->volume(); }
QString PlayerController::errorString() const { return m_player->errorString(); }
int PlayerController::playbackMode() const { return m_playbackMode; }

bool PlayerController::currentFavorite() const
{
    return m_currentIndex >= 0 && m_currentIndex < m_playlist->count()
        && m_favorites.contains(favoriteKey(m_playlist->urlAt(m_currentIndex)));
}

QString PlayerController::title() const
{
    const QString t = m_player->metaData().value(QMediaMetaData::Title).toString();
    return t.isEmpty() ? m_player->source().fileName() : t;
}

QString PlayerController::artist() const
{
    // ffmpeg 后端通常不填 Author：按 轨艺人 -> 专辑艺人 的顺序取第一个非空，无则留空
    const QMediaMetaData md = m_player->metaData();
    for (auto key : { QMediaMetaData::Author, QMediaMetaData::ContributingArtist, QMediaMetaData::AlbumArtist }) {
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
    const QImage cover = m_player->metaData().value(QMediaMetaData::CoverArtImage).value<QImage>();
    if (cover.isNull())
        return {};   // 无封面 -> QML 回退默认背景图
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    cover.save(&buffer, "PNG");
    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(bytes.toBase64());
}

void PlayerController::setVolume(float volume)
{
    m_audioOutput->setVolume(qBound(0.0f, volume, 1.0f));
}

void PlayerController::setPlaybackMode(int mode)
{
    if (mode < RepeatOnce || mode > Shuffle || mode == m_playbackMode)
        return;
    m_playbackMode = mode;
    emit playbackModeChanged();
}

void PlayerController::cyclePlaybackMode()
{
    setPlaybackMode(m_playbackMode == Shuffle ? RepeatOnce : m_playbackMode + 1);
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
    saveState();
    emit currentFavoriteChanged();
}

QString PlayerController::favoriteKey(const QUrl &url)
{
    // 本地文件按规范化路径记忆：移除再添加、重复添加都指向同一个喜欢状态
    return url.isLocalFile() ? QDir::cleanPath(url.toLocalFile()) : url.toString();
}

void PlayerController::play()
{
    if (m_playlist->count() == 0)
        return;
    if (m_currentIndex < 0)
        setCurrentIndex(0);
    m_player->play();
}

void PlayerController::pause() { m_player->pause(); }

void PlayerController::togglePlay()
{
    if (isPlaying()) pause(); else play();
}

void PlayerController::stop() { m_player->stop(); }

void PlayerController::seek(qint64 ms) { m_player->setPosition(ms); }

void PlayerController::setCurrentIndex(int index)
{
    if (index < 0 || index >= m_playlist->count())
        return;
    m_currentIndex = index;
    m_player->setSource(m_playlist->urlAt(index));
    emit currentIndexChanged();
}

void PlayerController::playAt(int index)
{
    if (index < 0 || index >= m_playlist->count())
        return;
    if (index == m_currentIndex && isPlaying()) {   // 点当前正在播的那首 → 暂停
        pause();
        return;
    }
    setCurrentIndex(index);
    m_player->play();
}

void PlayerController::next()
{
    const int count = m_playlist->count();
    if (count == 0)
        return;
    const int base = qMax(m_currentIndex, 0);
    int index;
    if (m_playbackMode == Shuffle && count > 1) {
        do { index = QRandomGenerator::global()->bounded(count); } while (index == m_currentIndex);
    } else {
        index = (base + 1) % count;      // 手动切歌始终循环
    }
    setCurrentIndex(index);
    m_player->play();
}

void PlayerController::previous()
{
    const int count = m_playlist->count();
    if (count == 0)
        return;
    const int base = qMax(m_currentIndex, 0);
    setCurrentIndex((base - 1 + count) % count);
    m_player->play();
}

void PlayerController::addFiles(const QList<QUrl> &urls)
{
    m_playlist->appendUrls(urls);
    saveState();
}

void PlayerController::removeAt(int index)
{
    if (index < 0 || index >= m_playlist->count())
        return;
    const bool wasPlaying = isPlaying();
    const bool removingCurrent = (index == m_currentIndex);
    m_playlist->removeAt(index);

    if (m_playlist->count() == 0) {
        m_currentIndex = -1;
        emit currentIndexChanged();
        stop();
        return;
    }
    if (removingCurrent) {
        // 移除的正是当前播放的那首：切到同一位置的新歌（末尾则退一格），原来在播就继续播
        setCurrentIndex(qMin(index, m_playlist->count() - 1));
        if (wasPlaying)
            m_player->play();
    } else if (index < m_currentIndex) {
        m_currentIndex -= 1;   // 当前歌曲索引前移，播放不中断
        emit currentIndexChanged();
    }
    saveState();
}

void PlayerController::clearPlaylist()
{
    stop();
    m_playlist->clear();
    if (m_currentIndex != -1) {
        m_currentIndex = -1;
        emit currentIndexChanged();
    }
    saveState();   // 清空列表不清空喜欢集合
}

void PlayerController::handleEndOfMedia()
{
    const int count = m_playlist->count();
    if (count == 0) {
        stop();
        return;
    }
    switch (m_playbackMode) {
    case RepeatOnce:
        m_player->setPosition(0);
        m_player->play();
        return;
    case Sequential:
        if (m_currentIndex + 1 >= count) {   // 顺序播放到末尾就停
            stop();
            return;
        }
        setCurrentIndex(m_currentIndex + 1);
        break;
    case LoopAll:
        setCurrentIndex((qMax(m_currentIndex, 0) + 1) % count);
        break;
    case Shuffle:
        setCurrentIndex(count > 1 ? QRandomGenerator::global()->bounded(count) : m_currentIndex);
        break;
    }
    m_player->play();
}

void PlayerController::handleError()
{
    // 对应旧 QML 的 onError：坏文件直接移出列表，然后继续播
    if (m_currentIndex < 0) {
        stop();
        return;
    }
    const bool wasPlaying = isPlaying();
    m_playlist->removeAt(m_currentIndex);
    if (m_playlist->count() == 0) {
        m_currentIndex = -1;
        emit currentIndexChanged();
        stop();
        return;
    }
    setCurrentIndex(qMin(m_currentIndex, m_playlist->count() - 1));
    if (wasPlaying)   // 启动恢复探测到坏文件时只移除，不自动播放
        m_player->play();
}

QString PlayerController::formatTime(qint64 ms)
{
    const qint64 totalSeconds = qMax<qint64>(ms, 0) / 1000;
    return QStringLiteral("%1:%2")
        .arg(totalSeconds / 60, 2, 10, QLatin1Char('0'))
        .arg(totalSeconds % 60, 2, 10, QLatin1Char('0'));
}

void PlayerController::loadState()
{
    QSettings settings;   // org/app 名在 main.cpp 设置；键位兼容旧 Qt5 版配置

    const QStringList favoriteKeys = settings.value(QStringLiteral("favorites/urls")).toStringList();
    for (const QString &key : favoriteKeys) {
        if (!key.isEmpty())
            m_favorites.insert(key);
    }

    // 恢复列表：已不存在的本地文件直接丢弃（与“坏文件自动移出”一致），当前索引随之重映射
    const QStringList savedUrls = settings.value(QStringLiteral("playlist/urls")).toStringList();
    const int savedIndex = settings.value(QStringLiteral("playlist/currentIndex"), -1).toInt();
    QList<QUrl> restored;
    int restoredIndex = -1;
    int removedBefore = 0;
    for (int i = 0; i < savedUrls.size(); ++i) {
        const QUrl url(savedUrls.at(i));
        const bool usable = url.isLocalFile() ? QFileInfo::exists(url.toLocalFile())
                                              : (url.isValid() && !url.isRelative());
        if (usable) {
            if (i == savedIndex)
                restoredIndex = restored.size();
            restored.append(url);
        } else if (i < savedIndex) {
            ++removedBefore;
        }
    }
    // 当前歌本身被丢弃时，落到它后面第一首幸存的歌
    if (restoredIndex < 0 && savedIndex >= 0 && !restored.isEmpty())
        restoredIndex = qMin(savedIndex - removedBefore, restored.size() - 1);
    m_playlist->appendUrls(restored);

    // 先恢复音量再恢复模式：setPlaybackMode 可能触发 playbackModeChanged -> saveState，
    // 若音量尚未恢复会把默认音量写回配置、覆盖存档值
    setVolume(settings.value(QStringLiteral("playback/volume"), 0.7f).toFloat());
    setPlaybackMode(settings.value(QStringLiteral("playback/loopMode"), LoopAll).toInt());

    if (restoredIndex >= 0)
        setCurrentIndex(restoredIndex);   // 只加载源，不播放
    emit currentFavoriteChanged();
}

void PlayerController::saveState()
{
    QSettings settings;

    QStringList urls;
    urls.reserve(m_playlist->count());
    for (int i = 0; i < m_playlist->count(); ++i)
        urls.append(m_playlist->urlAt(i).toString());
    settings.setValue(QStringLiteral("playlist/urls"), urls);
    settings.setValue(QStringLiteral("playlist/currentIndex"), m_currentIndex);

    QStringList favorites = m_favorites.values();
    favorites.sort();   // 稳定顺序，配置文件不抖动
    settings.setValue(QStringLiteral("favorites/urls"), favorites);

    settings.setValue(QStringLiteral("playback/loopMode"), m_playbackMode);
    settings.setValue(QStringLiteral("playback/volume"), volume());
    settings.sync();
}
