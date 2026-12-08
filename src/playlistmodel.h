#ifndef PLAYLISTMODEL_H
#define PLAYLISTMODEL_H

#include <QAbstractListModel>
#include <QList>
#include <QSet>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

/*
 * 播放列表数据源。
 *
 * 每个条目带一个 availability：
 *  - Available：文件存在且没被标记为坏文件；
 *  - Missing：启动/播放前检查发现本地文件不存在（保留，不删除）；
 *  - Unplayable：QMediaPlayer 报错（保留，供用户重试/手动删除）。
 *
 * 可用性只存在于当前会话，不写配置；启动时重新检查，避免“临时拔盘”
 * 把用户的永久歌单删掉。
 */
class PlaylistModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("通过 Player.playlist 访问")

    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        SourceRole = Qt::UserRole + 1,
        TitleRole,
        AvailabilityRole
    };

    enum Availability {
        Available,
        Missing,
        Unplayable
    };
    Q_ENUM(Availability)

    explicit PlaylistModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // 返回第一个新增行的下标；全部重复/无效时返回 -1。
    int addUrls(const QList<QUrl> &urls);
    void removeAt(int index);
    void clear();

    int count() const;
    QUrl urlAt(int index) const;
    QString titleAt(int index) const;
    Availability availabilityAt(int index) const;

    void setAvailability(int index, Availability availability);
    // 重新检查本地文件；文件恢复时自动从 Missing 变回 Available。
    Availability refreshAvailability(int index);

    // 从 from 的下一个/上一个开始，找到第一个 Available；wrap=false 时不跨首尾。
    int nextPlayable(int from, int direction, bool wrap) const;
    QList<int> playableIndices() const;

signals:
    void countChanged();

private:
    struct Entry
    {
        QUrl url;
        QString title;
        Availability availability = Available;
    };

    static QString keyForUrl(const QUrl &url);
    static Availability availabilityForUrl(const QUrl &url);

    QList<Entry> m_entries;
    QSet<QString> m_keys;
};

#endif // PLAYLISTMODEL_H