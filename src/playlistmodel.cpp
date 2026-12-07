#include "playlistmodel.h"
#include <QFileInfo>

PlaylistModel::PlaylistModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int PlaylistModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_urls.size();
}

QVariant PlaylistModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_urls.size())
        return {};
    const QUrl &url = m_urls.at(index.row());
    switch (role) {
    case SourceRole:
        return url;
    case TitleRole: {
        // 替代原 QML 里的 getFileName() 正则
        const QString name = QFileInfo(url.toLocalFile()).fileName();
        return name.isEmpty() ? url.fileName() : name;
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> PlaylistModel::roleNames() const
{
    return {
        { SourceRole, QByteArrayLiteral("source") },
        { TitleRole,  QByteArrayLiteral("title")  }
    };
}

int PlaylistModel::count() const { return m_urls.size(); }

QUrl PlaylistModel::urlAt(int row) const
{
    return (row >= 0 && row < m_urls.size()) ? m_urls.at(row) : QUrl();
}

void PlaylistModel::appendUrls(const QList<QUrl> &urls)
{
    if (urls.isEmpty())
        return;
    beginInsertRows(QModelIndex(), m_urls.size(), m_urls.size() + urls.size() - 1);
    m_urls.append(urls);
    endInsertRows();
}

void PlaylistModel::removeAt(int row)
{
    if (row < 0 || row >= m_urls.size())
        return;
    beginRemoveRows(QModelIndex(), row, row);
    m_urls.removeAt(row);
    endRemoveRows();
}

void PlaylistModel::clear()
{
    if (m_urls.isEmpty())
        return;
    beginResetModel();
    m_urls.clear();
    endResetModel();
}
