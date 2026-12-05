#include "playlistfiltermodel.h"

#include "playlistmodel.h"

PlaylistFilterModel::PlaylistFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
    // 歌单里 duration/封面等 role 会通过 dataChanged 更新；动态过滤保证
    // 这些变化立即反映到搜索结果，而不是等下一次 setFilterText。
    setDynamicSortFilter(true);
}

void PlaylistFilterModel::setFilterText(const QString &text)
{
    if (m_filterText == text)
        return;

    // Qt 6.9 起 invalidateFilter 被 begin/endFilterChange 取代；用版本守卫
    // 保留 CMake 声明的 Qt 6.5 兼容性，同时在当前 Qt 6.12 零 deprecation 警告。
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    beginFilterChange();
    m_filterText = text;
    endFilterChange();
#else
    m_filterText = text;
    invalidateFilter();
#endif
    emit filterTextChanged();
}

int PlaylistFilterModel::sourceRow(int proxyRow) const
{
    if (proxyRow < 0)
        return -1;
    const QModelIndex proxyIndex = index(proxyRow, 0);
    if (!proxyIndex.isValid())
        return -1;
    return mapToSource(proxyIndex).row();
}

int PlaylistFilterModel::proxyRow(int sourceRow) const
{
    if (!sourceModel() || sourceRow < 0)
        return -1;
    const QModelIndex sourceIndex = sourceModel()->index(sourceRow, 0);
    if (!sourceIndex.isValid())
        return -1;
    return mapFromSource(sourceIndex).row();
}

bool PlaylistFilterModel::filterAcceptsRow(int sourceRow,
                                           const QModelIndex &sourceParent) const
{
    if (m_filterText.isEmpty())
        return true;

    if (!sourceModel())
        return false;

    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!index.isValid())
        return false;

    const QString title = index.data(PlaylistModel::TitleRole).toString();
    const QString artist = index.data(PlaylistModel::ArtistRole).toString();

    // contains + CaseInsensitive：中英文都按“包含”匹配，空串在函数开头已放行。
    return title.contains(m_filterText, Qt::CaseInsensitive)
        || artist.contains(m_filterText, Qt::CaseInsensitive);
}