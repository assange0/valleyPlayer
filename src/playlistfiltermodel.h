#pragma once

#include <QSortFilterProxyModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

/*
 * PlaylistFilterModel —— 歌单搜索代理（M3）。
 *
 * 为什么不用 QSortFilterProxyModel::setFilterRole 只匹配一个 role：
 * 搜索必须同时命中标题和歌手（用户可能记得“安琴”也可能记得“传奇”），
 * 单个 filterRole 只能二选一。故重写 filterAcceptsRow，对 TitleRole 和
 * ArtistRole 分别做 CaseInsensitive contains。
 *
 * sourceModel 不需要在这里重新声明 Q_PROPERTY：QAbstractProxyModel 基类
 * 已经暴露了 sourceModel（READ/WRITE/NOTIFY sourceModelChanged），QML 里
 * `PlaylistFilterModel { sourceModel: ... }` 可以直接赋值。重复声明同名
 * 属性只会让元对象出现两份定义，反而容易被 QML 误读。
 */
class PlaylistFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText
               NOTIFY filterTextChanged)

public:
    explicit PlaylistFilterModel(QObject *parent = nullptr);

    QString filterText() const { return m_filterText; }
    void setFilterText(const QString &text);

    // QML 的 TrackRow.index 是代理行号；播放/删除必须换回真实歌单行号，
    // 否则筛选状态下会操作错歌。当前曲高亮则反向从 source 行找代理行。
    Q_INVOKABLE int sourceRow(int proxyRow) const;
    Q_INVOKABLE int proxyRow(int sourceRow) const;

signals:
    void filterTextChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_filterText;
};