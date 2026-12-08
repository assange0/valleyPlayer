#include "settingsstore.h"

SettingsStore::SettingsStore() = default;

SettingsStore::Snapshot SettingsStore::load()
{
    Snapshot state;
    state.urls = m_settings.value(QStringLiteral("playlist/urls")).toStringList();
    state.currentIndex = m_settings.value(QStringLiteral("playlist/currentIndex"), -1).toInt();
    state.favorites = m_settings.value(QStringLiteral("favorites/urls")).toStringList();
    state.loopMode = m_settings.value(QStringLiteral("playback/loopMode"), 3).toInt();
    state.volume = m_settings.value(QStringLiteral("playback/volume"), 0.7).toDouble();
    state.muted = m_settings.value(QStringLiteral("playback/muted"), false).toBool();
    return state;
}

void SettingsStore::savePlaylist(const QStringList &urls, int currentIndex)
{
    m_settings.setValue(QStringLiteral("playlist/urls"), urls);
    m_settings.setValue(QStringLiteral("playlist/currentIndex"), currentIndex);
}

void SettingsStore::saveCurrentIndex(int currentIndex)
{
    m_settings.setValue(QStringLiteral("playlist/currentIndex"), currentIndex);
}

void SettingsStore::saveFavorites(const QStringList &favorites)
{
    m_settings.setValue(QStringLiteral("favorites/urls"), favorites);
}

void SettingsStore::savePlayback(int loopMode, double volume, bool muted)
{
    m_settings.setValue(QStringLiteral("playback/loopMode"), loopMode);
    m_settings.setValue(QStringLiteral("playback/volume"), volume);
    m_settings.setValue(QStringLiteral("playback/muted"), muted);
}

void SettingsStore::sync()
{
    m_settings.sync();
}