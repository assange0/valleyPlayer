#pragma once

#include <QImage>
#include <QQuickImageProvider>
#include <QSize>

/*
 * CoverProvider —— QML 封面图片提供者（image://cover/...）。
 *
 * QQuickImageProvider 的工作方式：QML Image 的 source 写成
 * `image://cover/<id>` 时，Qt Quick 不会走文件加载，而是按 provider id
 * （这里注册为 "cover"）找到本对象并调用 requestImage()。因此封面可以完全
 * 留在 C++/QMediaPlayer 的 QImage 里，不需要落盘、也不需要用 context
 * property 把 QImage 塞给 QML。
 *
 * id 只用做缓存区分；实际内容永远取 PlayerController 当前曲目的 coverImage。
 * QML 侧用 "image://cover/" + currentIndex 让切歌时 source 变化，并配
 * cache: false 避免 Qt 把上一首的封面缓存复用。
 */
class CoverProvider : public QQuickImageProvider
{
public:
    CoverProvider();

    QImage requestImage(const QString &id, QSize *size,
                        const QSize &requestedSize) override;
};