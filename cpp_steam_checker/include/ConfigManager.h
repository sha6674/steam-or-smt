#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include "DataModels.h"

class ConfigManager : public QObject {
    Q_OBJECT
public:
    explicit ConfigManager(QObject* parent = nullptr);
    ~ConfigManager() override = default;

    static ConfigManager& instance();

    // Settings access
    AppSettings settings() const { return m_settings; }
    void setSettings(const AppSettings& s) { m_settings = s; save(); }

    // Individual getters/setters
    int workerThreads() const { return m_settings.workerThreads; }
    void setWorkerThreads(int v) { m_settings.workerThreads = v; save(); }

    int requestTimeout() const { return m_settings.requestTimeout; }
    void setRequestTimeout(int v) { m_settings.requestTimeout = v; save(); }

    double checkDelay() const { return m_settings.checkDelay; }
    void setCheckDelay(double v) { m_settings.checkDelay = v; save(); }

    bool showGames() const { return m_settings.showGames; }
    void setShowGames(bool v) { m_settings.showGames = v; save(); }

    int maxGamesShown() const { return m_settings.maxGamesShown; }
    void setMaxGamesShown(int v) { m_settings.maxGamesShown = v; save(); }

    QString proxyMode() const { return m_settings.proxyMode; }
    void setProxyMode(const QString& v) { m_settings.proxyMode = v; save(); }

    QString proxyUrl() const { return m_settings.proxyUrl; }
    void setProxyUrl(const QString& v) { m_settings.proxyUrl = v; save(); }

    QString proxyListPath() const { return m_settings.proxyListPath; }
    void setProxyListPath(const QString& v) { m_settings.proxyListPath = v; save(); }

    QString comboFilePath() const { return m_settings.comboFilePath; }
    void setComboFilePath(const QString& v) { m_settings.comboFilePath = v; save(); }

    QString outputDir() const { return m_settings.outputDir; }
    void setOutputDir(const QString& v) { m_settings.outputDir = v; save(); }

    bool autoSaveHits() const { return m_settings.autoSaveHits; }
    void setAutoSaveHits(bool v) { m_settings.autoSaveHits = v; save(); }

    bool playSoundOnHit() const { return m_settings.playSoundOnHit; }
    void setPlaySoundOnHit(bool v) { m_settings.playSoundOnHit = v; save(); }

    QString theme() const { return m_settings.theme; }
    void setTheme(const QString& v) { m_settings.theme = v; save(); emit themeChanged(v); }

    // Window geometry
    void saveGeometry(const QByteArray& geom) { m_settings_geom = geom; save(); }
    QByteArray geometry() const { return m_settings_geom; }

    void saveState(const QByteArray& state) { m_settings_state = state; save(); }
    QByteArray state() const { return m_settings_state; }

signals:
    void themeChanged(const QString& theme);
    void settingsChanged();

private:
    void load();
    void save();

    QSettings* m_settings = nullptr;
    AppSettings m_settings{};
    QByteArray m_settings_geom;
    QByteArray m_settings_state;
};
