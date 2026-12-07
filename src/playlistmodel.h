#ifndef PLAYLISTMODEL_H
#define PLAYLISTMODEL_H

#include <QAbstractListModel>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class PlaylistModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("通过 Player.playlist 访问")

public:
    enum Roles {
        SourceRole = Qt::UserRole + 1,
        TitleRole
    };

    explicit PlaylistModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const;
    QUrl urlAt(int row) const;

    void appendUrls(const QList<QUrl> &urls);
    void removeAt(int row);
    void clear();

private:
    QList<QUrl> m_urls;
};

#endif // PLAYLISTMODEL_H
