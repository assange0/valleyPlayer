#include "playlistmodel.h"

#include "nameparser.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

PlaylistModel::PlaylistModel(QObject *parent)
    : QAbstractListModel(parent)
{
    // 500ms 防抖：连续拖入一批文件只写一次盘；也避免拖动排序时每步写盘。
    m_saveTimer.setSingleShot(true);
    m_saveTimer.setInterval(500);
    connect(&m_saveTimer, &QTimer::timeout, this, &PlaylistModel::saveNow);

    // PlayerController 是 C++ 托管的进程级单例，正常退出时不会析构 model；
    // 因此必须在 aboutToQuit 把防抖窗口里的改动强制落盘。
    if (QCoreApplication *app = QCoreApplication::instance()) {
        connect(app, &QCoreApplication::aboutToQuit, this, [this] {
            if (m_dirty || m_saveTimer.isActive())
                saveNow();
        });
    }

    load();
}

PlaylistModel::~PlaylistModel()
{
    // 窗口/测试对象销毁时把还在防抖窗口内的改动落盘，避免丢最后一批操作。
    if (m_dirty || m_saveTimer.isActive())
        saveNow();
}

int PlaylistModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant PlaylistModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};

    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
        return entry.title;
    case UrlRole:
        return entry.url;
    case TitleRole:
        return entry.title;
    case ArtistRole:
        return entry.artist;
    case DurationRole:
        return entry.duration;
    case FileNameRole:
        return entry.fileName;
    default:
        return {};
    }
}

QHash<int, QByteArray> PlaylistModel::roleNames() const
{
    return {
        { UrlRole, QByteArrayLiteral("url") },
        { TitleRole, QByteArrayLiteral("title") },
        { ArtistRole, QByteArrayLiteral("artist") },
        { DurationRole, QByteArrayLiteral("duration") },
        { FileNameRole, QByteArrayLiteral("fileName") },
    };
}

int PlaylistModel::addUrls(const QList<QUrl> &urls)
{
    QList<Entry> accepted;
    QSet<QString> acceptedKeys;

    for (const QUrl &input : urls) {
        // M1 是本地播放器：非本地 URL 直接忽略，未落盘的 URL 也过滤。
        if (!input.isLocalFile())
            continue;

        const QFileInfo info(input.toLocalFile());
        if (!info.exists() || !info.isFile())
            continue;

        QString canonical = info.canonicalFilePath();
        if (canonical.isEmpty())
            canonical = info.absoluteFilePath();

        if (m_urlKeys.contains(canonical) || acceptedKeys.contains(canonical))
            continue;

        const QUrl url = QUrl::fromLocalFile(canonical);
        const ParsedTrackName parsed = NameParser::parseFileName(url);

        Entry entry;
        entry.url = url;
        entry.title = parsed.title;
        entry.artist = parsed.artist;
        entry.fileName = QFileInfo(canonical).fileName();
        entry.duration = 0;

        accepted.append(entry);
        acceptedKeys.insert(canonical);
    }

    if (accepted.isEmpty())
        return -1;

    const int first = m_entries.size();
    beginInsertRows(QModelIndex(), first, first + accepted.size() - 1);
    m_entries.append(accepted);
    m_urlKeys.unite(acceptedKeys);
    endInsertRows();

    emit countChanged();
    emit totalDurationChanged();
    scheduleSave();
    return first;
}

void PlaylistModel::removeAt(int index)
{
    if (index < 0 || index >= m_entries.size())
        return;

    beginRemoveRows(QModelIndex(), index, index);
    m_urlKeys.remove(m_entries.at(index).url.toLocalFile());
    m_entries.removeAt(index);
    endRemoveRows();

    emit countChanged();
    emit totalDurationChanged();
    scheduleSave();
}

void PlaylistModel::clear()
{
    if (m_entries.isEmpty())
        return;

    // 不用 beginResetModel：清空同样要保留细粒度信号语义，M3 的列表动画
    // 和 controller 的当前曲修正都依赖 rowsRemoved。
    beginRemoveRows(QModelIndex(), 0, m_entries.size() - 1);
    m_entries.clear();
    m_urlKeys.clear();
    endRemoveRows();

    emit countChanged();
    emit totalDurationChanged();

    // 清空后 currentIndex 也没有意义；controller 会同步修正，但 model 单独
    // 使用（测试/未来复用）时也不能把旧下标写回 JSON。
    if (m_savedCurrentIndex != -1) {
        m_savedCurrentIndex = -1;
        emit savedCurrentIndexChanged();
    }
    scheduleSave();
}

void PlaylistModel::move(int from, int to)
{
    if (from < 0 || from >= m_entries.size() || to < 0 || to >= m_entries.size() || from == to)
        return;

    // Qt 的 destinationChild 是“插入到该行之前”的原始坐标；向下移动时要 +1，
    // 否则 beginMoveRows 的断言/结果会偏差一位。
    const int destinationChild = to > from ? to + 1 : to;
    if (!beginMoveRows(QModelIndex(), from, from, QModelIndex(), destinationChild))
        return;

    m_entries.move(from, to);
    endMoveRows();

    scheduleSave();
}

void PlaylistModel::setSavedCurrentIndex(int index)
{
    const int normalized = qMax(-1, index);
    if (m_savedCurrentIndex == normalized)
        return;

    m_savedCurrentIndex = normalized;
    emit savedCurrentIndexChanged();
    scheduleSave();
}

void PlaylistModel::setDuration(int index, qint64 duration)
{
    if (index < 0 || index >= m_entries.size())
        return;

    const qint64 clamped = qMax<qint64>(0, duration);
    if (m_entries.at(index).duration == clamped)
        return;

    m_entries[index].duration = clamped;
    emit dataChanged(this->index(index, 0), this->index(index, 0), { DurationRole });
    emit totalDurationChanged();
    scheduleSave();
}

int PlaylistModel::count() const
{
    return m_entries.size();
}

qint64 PlaylistModel::totalDuration() const
{
    qint64 total = 0;
    for (const Entry &entry : m_entries)
        total += entry.duration;
    return total;
}

QUrl PlaylistModel::urlAt(int index) const
{
    return index >= 0 && index < m_entries.size() ? m_entries.at(index).url : QUrl();
}

QString PlaylistModel::titleAt(int index) const
{
    return index >= 0 && index < m_entries.size() ? m_entries.at(index).title : QString();
}

QString PlaylistModel::artistAt(int index) const
{
    return index >= 0 && index < m_entries.size() ? m_entries.at(index).artist : QString();
}

qint64 PlaylistModel::durationAt(int index) const
{
    return index >= 0 && index < m_entries.size() ? m_entries.at(index).duration : 0;
}

QString PlaylistModel::storageFilePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty())
        dir = QDir::homePath() + QStringLiteral("/.valleyPlayer");
    return dir + QStringLiteral("/playlist.json");
}

void PlaylistModel::load()
{
    QFile file(storageFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError)
        return;

    QJsonArray entries;
    bool hasSavedIndex = false;
    if (doc.isArray()) {
        // 兼容最早可能出现的纯 URL 数组格式。
        entries = doc.array();
    } else if (doc.isObject()) {
        const QJsonObject rootObject = doc.object();
        entries = rootObject.value(QStringLiteral("entries")).toArray();
        if (rootObject.contains(QStringLiteral("currentIndex"))) {
            m_savedCurrentIndex = rootObject.value(QStringLiteral("currentIndex")).toInt(-1);
            hasSavedIndex = true;
        }
    }

    // 迁移：M1/M2 把 currentIndex 放在 QSettings playback/currentIndex，
    // M3 起收进 playlist.json。只在 JSON 明确缺少字段时读一次旧键并删除，
    // 避免新版本每次启动都被旧键覆盖。
    if (!hasSavedIndex) {
        QSettings legacy;
        const QString legacyKey = QStringLiteral("playback/currentIndex");
        if (legacy.contains(legacyKey)) {
            m_savedCurrentIndex = legacy.value(legacyKey).toInt();
            legacy.remove(legacyKey);
            legacy.sync();
        }
    }

    QSet<QString> loadedKeys;
    for (const QJsonValue &value : entries) {
        QString urlString;
        qint64 duration = 0;

        if (value.isString()) {
            urlString = value.toString();
        } else if (value.isObject()) {
            const QJsonObject object = value.toObject();
            urlString = object.value(QStringLiteral("url")).toString();
            duration = static_cast<qint64>(object.value(QStringLiteral("duration")).toDouble(0));
        }

        const QUrl url(urlString);
        if (!url.isLocalFile())
            continue;

        // 启动恢复时同样过滤已被移动/删除的文件，不让坏路径进入歌单。
        const QFileInfo info(url.toLocalFile());
        if (!info.exists() || !info.isFile())
            continue;

        QString canonical = info.canonicalFilePath();
        if (canonical.isEmpty())
            canonical = info.absoluteFilePath();
        if (loadedKeys.contains(canonical))
            continue;

        const QUrl canonicalUrl = QUrl::fromLocalFile(canonical);
        const ParsedTrackName parsed = NameParser::parseFileName(canonicalUrl);

        Entry entry;
        entry.url = canonicalUrl;
        entry.title = parsed.title;
        entry.artist = parsed.artist;
        entry.fileName = QFileInfo(canonical).fileName();
        entry.duration = qMax<qint64>(0, duration);
        m_entries.append(entry);
        loadedKeys.insert(canonical);
    }

    m_urlKeys = loadedKeys;
}

void PlaylistModel::scheduleSave()
{
    m_dirty = true;
    m_saveTimer.start();
}

void PlaylistModel::saveNow()
{
    if (!m_dirty)
        return;

    const QString path = storageFilePath();
    const QFileInfo fileInfo(path);
    if (!QDir().mkpath(fileInfo.absolutePath())) {
        qWarning("PlaylistModel: cannot create data directory %s",
                 qPrintable(fileInfo.absolutePath()));
        return;
    }

    QJsonArray entries;
    for (const Entry &entry : m_entries) {
        QJsonObject object;
        object.insert(QStringLiteral("url"), entry.url.toString());
        object.insert(QStringLiteral("duration"), static_cast<double>(entry.duration));
        entries.append(object);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    // currentIndex 与 entries 同文档原子写入；迁移后不再依赖 QSettings。
    root.insert(QStringLiteral("currentIndex"), m_savedCurrentIndex);
    root.insert(QStringLiteral("entries"), entries);

    // QSaveFile 写临时文件后原子 rename，避免播放中崩溃留下半个 JSON。
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning("PlaylistModel: cannot write %s", qPrintable(path));
        return;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        qWarning("PlaylistModel: cannot commit %s", qPrintable(path));
        return;
    }

    m_dirty = false;
}