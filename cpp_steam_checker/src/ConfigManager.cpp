#include "ConfigManager.h"
#include <QStandardPaths>
#include <QDir>

ConfigManager::ConfigManager(QObject* parent) : QObject(parent) {
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    QString configFile = configDir + "/steam_checker.ini";
    m_settings = new QSettings(configFile, QSettings::IniFormat, this);
    load();
}

ConfigManager& ConfigManager::instance() {
    static ConfigManager inst;
    return inst;
}

void ConfigManager::load() {
    m_settings->beginGroup("General");
    m_settings.workerThreads = m_settings->value("workerThreads", 10).toInt();
    m_settings.requestTimeout = m_settings->value("requestTimeout", 20000).toInt();
    m_settings.checkDelay = m_settings->value("checkDelay", 1.0).toDouble();
    m_settings.showGames = m_settings->value("showGames", true).toBool();
    m_settings.maxGamesShown = m_settings->value("maxGamesShown", 20).toInt();
    m_settings.autoSaveHits = m_settings->value("autoSaveHits", true).toBool();
    m_settings.playSoundOnHit = m_settings->value("playSoundOnHit", false).toBool();
    m_settings.theme = m_settings->value("theme", "dark").toString();
    m_settings->endGroup();

    m_settings->beginGroup("Proxy");
    m_settings.proxyMode = m_settings->value("proxyMode", "direct").toString();
    m_settings.proxyUrl = m_settings->value("proxyUrl", "").toString();
    m_settings.proxyListPath = m_settings->value("proxyListPath", "").toString();
    m_settings->endGroup();

    m_settings->beginGroup("Paths");
    m_settings.comboFilePath = m_settings->value("comboFilePath", "").toString();
    m_settings.outputDir = m_settings->value("outputDir", QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).toString();
    m_settings->endGroup();

    m_settings->beginGroup("Window");
    m_settings_geom = m_settings->value("geometry").toByteArray();
    m_settings_state = m_settings->value("windowState").toByteArray();
    m_settings->endGroup();
}

void ConfigManager::save() {
    m_settings->beginGroup("General");
    m_settings->setValue("workerThreads", m_settings.workerThreads);
    m_settings->setValue("requestTimeout", m_settings.requestTimeout);
    m_settings->setValue("checkDelay", m_settings.checkDelay);
    m_settings->setValue("showGames", m_settings.showGames);
    m_settings->setValue("maxGamesShown", m_settings.maxGamesShown);
    m_settings->setValue("autoSaveHits", m_settings.autoSaveHits);
    m_settings->setValue("playSoundOnHit", m_settings.playSoundOnHit);
    m_settings->setValue("theme", m_settings.theme);
    m_settings->endGroup();

    m_settings->beginGroup("Proxy");
    m_settings->setValue("proxyMode", m_settings.proxyMode);
    m_settings->setValue("proxyUrl", m_settings.proxyUrl);
    m_settings->setValue("proxyListPath", m_settings.proxyListPath);
    m_settings->endGroup();

    m_settings->beginGroup("Paths");
    m_settings->setValue("comboFilePath", m_settings.comboFilePath);
    m_settings->setValue("outputDir", m_settings.outputDir);
    m_settings->endGroup();

    m_settings->beginGroup("Window");
    m_settings->setValue("geometry", m_settings_geom);
    m_settings->setValue("windowState", m_settings_state);
    m_settings->endGroup();

    m_settings->sync();
    emit settingsChanged();
}