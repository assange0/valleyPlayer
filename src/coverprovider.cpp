#include "coverprovider.h"

#include "playercontroller.h"

CoverProvider::CoverProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage CoverProvider::requestImage(const QString &id, QSize *size,
                                   const QSize &requestedSize)
{
    Q_UNUSED(id); // revision 只用于让 QML 重新请求；内容取当前曲目。

    const QImage cover = PlayerController::instance()->coverImage();
    if (size)
        *size = cover.size();

    if (cover.isNull() || requestedSize.isEmpty())
        return cover;

    return cover.scaled(requestedSize, Qt::KeepAspectRatioByExpanding,
                        Qt::SmoothTransformation);
}