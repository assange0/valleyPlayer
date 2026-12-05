#include "nameparser.h"

#include <QFileInfo>

namespace NameParser {

ParsedTrackName parseFileName(const QUrl &url)
{
    ParsedTrackName parsed;
    if (!url.isValid())
        return parsed;

    // QUrl::fileName() 返回路径最后一段并做百分号解码；对本地文件也适用。
    const QString fileName = url.fileName();
    if (fileName.isEmpty())
        return parsed;

    // completeBaseName 只去掉最后一个扩展名（"a.b.mp3" -> "a.b"），
    // 保留标题里可能存在的点号。
    QString base = QFileInfo(fileName).completeBaseName();
    if (base.isEmpty())
        base = fileName;

    static const QString separator = QStringLiteral(" - ");
    const int splitAt = base.indexOf(separator);
    if (splitAt <= 0 || splitAt + separator.size() >= base.size()) {
        parsed.title = base;
        return parsed;
    }

    const QString artist = base.left(splitAt).trimmed();
    const QString title = base.mid(splitAt + separator.size()).trimmed();
    if (artist.isEmpty() || title.isEmpty()) {
        // " - Title" / "Artist - " 这类残缺文件名不强行拆分，保留完整名。
        parsed.title = base;
        return parsed;
    }

    parsed.artist = artist;
    parsed.title = title;
    return parsed;
}

} // namespace NameParser