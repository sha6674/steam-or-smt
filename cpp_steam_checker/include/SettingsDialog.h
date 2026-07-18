#pragma once

#include <QDialog>
#include <QTabWidget>
#include "DataModels.h"

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(const AppSettings& settings, QWidget* parent = nullptr);

    AppSettings settings() const { return m_settings; }

private:
    void setupUI();
    void loadSettings();
    void applyTheme(const QString& theme);

    AppSettings m_settings;

    // General tab
    QSpinBox* m_workersSpin = nullptr;
    QSpinBox* m_timeoutSpin = nullptr;
    QDoubleSpinBox* m_delaySpin = nullptr;
    QCheckBox* m_showGamesCheck = nullptr;
    QSpinBox* m_maxGamesSpin = nullptr;
    QCheckBox* m_autoSaveCheck = nullptr;
    QCheckBox* m_soundCheck = nullptr;
    QComboBox* m_themeCombo = nullptr;

    // Proxy tab
    QComboBox* m_proxyModeCombo = nullptr;
    QLineEdit* m_proxyUrlEdit = nullptr;
    QLineEdit* m_proxyListEdit = nullptr;
    QPushButton* m_browseProxyListBtn = nullptr;

    // Paths tab
    QLineEdit* m_comboPathEdit = nullptr;
    QPushButton* m_browseComboBtn = nullptr;
    QLineEdit* m_outputDirEdit = nullptr;
    QPushButton* m_browseOutputBtn = nullptr;

    // Buttons
    QPushButton* m_okBtn = nullptr;
    QPushButton* m_cancelBtn = nullptr;
    QPushButton* m_applyBtn = nullptr;
};
