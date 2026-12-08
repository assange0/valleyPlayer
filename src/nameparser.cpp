#include "nameparser.h"

#include <QFileInfo>

namespace NameParser {

QString displayTitle(const QUrl &url)
{
    if (!url.isValid())
        return {};

    // QUrl::fileName() 会做百分号解码，本地路径和非本地 URL 都适用。
    const QString fileName = url.fileName();
    if (fileName.isEmpty())
        return url.toString();

    // completeBaseName 只去掉最后一个扩展名（"a.b.mp3" -> "a.b"）。
    const QString base = QFileInfo(fileName).completeBaseName();
    return base.isEmpty() ? fileName : base;
}

} // namespace NameParser