#ifndef SETTINGSSTORE_H
#define SETTINGSSTORE_H

#include <QSettings>
#include <QString>
#include <QStringList>

/*
 * QSettings 的唯一入口。
 *
 * 继续沿用旧版的键名和 INI 存储，避免迁移过程中丢配置：
 *   playlist/urls, playlist/currentIndex,
 *   favorites/urls, playback/loopMode, playback/volume, playback/muted
 *
 * 保存策略由 PlayerController 控制：切歌只写 currentIndex 并 debounce，
 * 增删/清空才写 urls，退出时 sync。
 */
class SettingsStore
{
public:
    struct Snapshot
    {
        QStringList urls;
        int currentIndex = -1;
        QStringList favorites;
        int loopMode = 3;
        double volume = 0.7;
        bool muted = false;
    };

    SettingsStore();

    Snapshot load();

    void savePlaylist(const QStringList &urls, int currentIndex);
    void saveCurrentIndex(int currentIndex);
    void saveFavorites(const QStringList &favorites);
    void savePlayback(int loopMode, double volume, bool muted);
    void sync();

    QString filePath() const { return m_settings.fileName(); }

private:
    QSettings m_settings;
};

#endif // SETTINGSSTORE_H