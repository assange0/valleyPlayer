#include "playlistmodel.h"

#include "nameparser.h"

#include <QDir>
#include <QFileInfo>

PlaylistModel::PlaylistModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int PlaylistModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_entries.size());
}

QVariant PlaylistModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};

    const Entry &entry = m_entries.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case TitleRole:
        return entry.title;
    case SourceRole:
        return entry.url;
    case AvailabilityRole:
        return entry.availability;
    default:
        return {};
    }
}

QHash<int, QByteArray> PlaylistModel::roleNames() const
{
    return {
        { SourceRole, QByteArrayLiteral("source") },
        { TitleRole, QByteArrayLiteral("title") },
        { AvailabilityRole, QByteArrayLiteral("availability") }
    };
}

int PlaylistModel::addUrls(const QList<QUrl> &urls)
{
    QList<Entry> additions;
    additions.reserve(urls.size());

    for (const QUrl &url : urls) {
        if (!url.isValid())
            continue;
        const QString key = keyForUrl(url);
        if (key.isEmpty() || m_keys.contains(key))
            continue;

        Entry entry;
        entry.url = url;
        entry.title = NameParser::displayTitle(url);
        entry.availability = availabilityForUrl(url);
        additions.append(entry);
        m_keys.insert(key);
    }

    if (additions.isEmpty())
        return -1;

    const int first = int(m_entries.size());
    beginInsertRows(QModelIndex(), first, first + int(additions.size()) - 1);
    m_entries.append(additions);
    endInsertRows();
    emit countChanged();
    return first;
}

void PlaylistModel::removeAt(int index)
{
    if (index < 0 || index >= m_entries.size())
        return;

    beginRemoveRows(QModelIndex(), index, index);
    m_keys.remove(keyForUrl(m_entries.at(index).url));
    m_entries.removeAt(index);
    endRemoveRows();
    emit countChanged();
}

void PlaylistModel::clear()
{
    if (m_entries.isEmpty())
        return;

    beginResetModel();
    m_entries.clear();
    m_keys.clear();
    endResetModel();
    emit countChanged();
}

int PlaylistModel::count() const
{
    return int(m_entries.size());
}

QUrl PlaylistModel::urlAt(int index) const
{
    return (index >= 0 && index < m_entries.size()) ? m_entries.at(index).url : QUrl();
}

QString PlaylistModel::titleAt(int index) const
{
    return (index >= 0 && index < m_entries.size()) ? m_entries.at(index).title : QString();
}

PlaylistModel::Availability PlaylistModel::availabilityAt(int index) const
{
    return (index >= 0 && index < m_entries.size()) ? m_entries.at(index).availability
                                                    : Availability::Missing;
}

void PlaylistModel::setAvailability(int index, Availability availability)
{
    if (index < 0 || index >= m_entries.size())
        return;
    Entry &entry = m_entries[index];
    if (entry.availability == availability)
        return;
    entry.availability = availability;
    const QModelIndex modelIndex = createIndex(index, 0);
    emit dataChanged(modelIndex, modelIndex, { AvailabilityRole });
}

PlaylistModel::Availability PlaylistModel::refreshAvailability(int index)
{
    if (index < 0 || index >= m_entries.size())
        return Availability::Missing;

    Entry &entry = m_entries[index];
    if (!entry.url.isLocalFile())
        return entry.availability;

    const bool exists = QFileInfo::exists(entry.url.toLocalFile());
    if (!exists && entry.availability != Availability::Unplayable)
        setAvailability(index, Availability::Missing);
    else if (exists && entry.availability == Availability::Missing)
        setAvailability(index, Availability::Available);

    return m_entries.at(index).availability;
}

int PlaylistModel::nextPlayable(int from, int direction, bool wrap) const
{
    if (m_entries.isEmpty())
        return -1;

    const int step = direction >= 0 ? 1 : -1;
    int index = from;
    if (index < 0)
        index = step > 0 ? -1 : int(m_entries.size());

    for (int tried = 0; tried < m_entries.size(); ++tried) {
        index += step;
        if (index < 0 || index >= m_entries.size()) {
            if (!wrap)
                return -1;
            index = (index + int(m_entries.size())) % int(m_entries.size());
        }
        if (m_entries.at(index).availability == Availability::Available)
            return index;
    }
    return -1;
}

QList<int> PlaylistModel::playableIndices() const
{
    QList<int> result;
    result.reserve(m_entries.size());
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).availability == Availability::Available)
            result.append(i);
    }
    return result;
}

QString PlaylistModel::keyForUrl(const QUrl &url)
{
    if (url.isLocalFile()) {
        const QString path = QDir::cleanPath(QFileInfo(url.toLocalFile()).absoluteFilePath());
        return path.isEmpty() ? QString() : path;
    }
    return url.isValid() ? url.toString() : QString();
}

PlaylistModel::Availability PlaylistModel::availabilityForUrl(const QUrl &url)
{
    if (!url.isLocalFile())
        return Availability::Available;
    return QFileInfo::exists(url.toLocalFile()) ? Availability::Available : Availability::Missing;
}