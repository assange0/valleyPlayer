#include "coverprovider.h"

#include "playercontroller.h"

CoverProvider::CoverProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage CoverProvider::requestImage(const QString &id, QSize *size,
                                   const QSize &requestedSize)
{
    Q_UNUSED(id); // "current"/index 只是缓存 key，内容以 controller 当前曲目为准

    const QImage cover = PlayerController::instance()->coverImage();
    if (size)
        *size = cover.size();

    if (cover.isNull() || requestedSize.isEmpty())
        return cover;

    // 保持宽高比铺满请求区域，交给 QML 的 fillMode/遮罩裁切；不拉伸变形。
    return cover.scaled(requestedSize, Qt::KeepAspectRatioByExpanding,
                        Qt::SmoothTransformation);
}