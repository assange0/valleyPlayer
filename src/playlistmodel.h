#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

/*
 * PlaylistModel —— QML 列表的数据源（M3 完整：细粒度信号 + currentIndex 持久化）。
 *
 * 为什么不是 QML 单例：歌单实例应该由 PlayerController 持有（一个播放器一份
 * 歌单），通过 `PlayerController.playlist` 暴露即可。QML_ELEMENT 只是让类型
 * 可被 QML 识别/实例化，避免像旧版 QML Playlist 那样把状态散落在视图里。
 *
 * 所有增删都走 beginInsertRows/beginRemoveRows/beginMoveRows 细粒度信号，
 * 不使用 model reset：ListView 的滚动位置和 delegate 动画依赖这些信号。
 */
class PlaylistModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(qint64 totalDuration READ totalDuration NOTIFY totalDurationChanged)
    // M3 起 currentIndex 跟歌单一起落 playlist.json；旧 QSettings 键只做一次性迁移。
    Q_PROPERTY(int savedCurrentIndex READ savedCurrentIndex WRITE setSavedCurrentIndex
               NOTIFY savedCurrentIndexChanged)

public:
    enum Roles {
        UrlRole = Qt::UserRole + 1,
        TitleRole,
        ArtistRole,
        DurationRole,
        FileNameRole
    };
    Q_ENUM(Roles)

    explicit PlaylistModel(QObject *parent = nullptr);
    ~PlaylistModel() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    // 返回第一个新插入的行；全部重复/不存在时返回 -1。QML 的
    // FileDialog.files（list<url>）可直接传入。
    Q_INVOKABLE int addUrls(const QList<QUrl> &urls);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void move(int from, int to);

    int count() const;
    qint64 totalDuration() const;
    int savedCurrentIndex() const { return m_savedCurrentIndex; }
    void setSavedCurrentIndex(int index);

    QUrl urlAt(int index) const;
    QString titleAt(int index) const;
    QString artistAt(int index) const;
    qint64 durationAt(int index) const;

    // PlayerController 在 durationChanged 时回填，M3 脚栏的总时长依赖它。
    // 不是 QML API：QML 只读 model 的 totalDuration。
    void setDuration(int index, qint64 duration);

    // 测试与持久化路径共用，避免测试自己拼 AppDataLocation。
    static QString storageFilePath();

signals:
    void countChanged();
    void totalDurationChanged();
    void savedCurrentIndexChanged();

private:
    struct Entry {
        QUrl url;
        QString title;
        QString artist;
        QString fileName;
        qint64 duration = 0;
    };

    void load();
    void scheduleSave();
    void saveNow();

    QList<Entry> m_entries;
    QSet<QString> m_urlKeys; // 去重键：canonicalFilePath（解析 symlink）
    QTimer m_saveTimer;
    int m_savedCurrentIndex = -1;
    bool m_dirty = false;
};