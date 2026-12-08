#ifndef COVERPROVIDER_H
#define COVERPROVIDER_H

#include <QImage>
#include <QQuickImageProvider>
#include <QSize>

/*
 * QML 封面图源：image://cover/<revision>
 *
 * 不再把封面编码成 PNG/Base64 data-URI；QML 只拿一个短 URL，
 * provider 直接返回 controller 当前曲目的 QImage，并按请求尺寸缩放。
 */
class CoverProvider : public QQuickImageProvider
{
public:
    CoverProvider();

    QImage requestImage(const QString &id, QSize *size,
                        const QSize &requestedSize) override;
};

#endif // COVERPROVIDER_H