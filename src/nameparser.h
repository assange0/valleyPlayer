#pragma once

#include <QString>
#include <QUrl>

struct ParsedTrackName {
    QString title;
    QString artist;
};

namespace NameParser {

/*
 * 从文件 URL 推导显示名：M1 不读 tag，先保证“文件名 -> 标题/艺术家”的规则
 * 可重复、可单测。规则：
 *   1. 取 URL 的 fileName（已解码），用 completeBaseName 去掉最后一个扩展名；
 *   2. 只按首个 " - " 拆分，左边 artist、右边 title；
 *   3. 多出的 " - " 全部保留在 title（例如“纯音乐 - 上海滩 - 钢琴版纯音乐”）；
 *   4. 没有 " - "，或拆分后一侧为空，则 title = 完整文件名，artist 留空。
 * 注意：不带空格的连字符（如“王菲-我也不想这样.ape”）不是分隔符，按规则
 * 整体作为 title——这与旧版“看到 dash 就乱拆”的行为不同，避免破坏 CJK 文件名。
 */
ParsedTrackName parseFileName(const QUrl &url);

} // namespace NameParser