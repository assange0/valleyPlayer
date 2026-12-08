#ifndef NAMEPARSER_H
#define NAMEPARSER_H

#include <QString>
#include <QUrl>

namespace NameParser {

// 播放列表里显示的名字：本地文件名去掉扩展名，保留标题中的点号。
// 例："/music/01 - Song.flac" -> "01 - Song"
QString displayTitle(const QUrl &url);

} // namespace NameParser

#endif // NAMEPARSER_H