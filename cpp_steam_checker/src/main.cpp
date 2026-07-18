#include <QApplication>
#include <QMainWindow>
#include <QSplitter>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QTimer>
#include <QDateTime>
#include <QDesktopServices>
#include <QUrl>
#include <QCloseEvent>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>
#include <QAction>
#include <QShortcut>
#include <QKeySequence>
#include <QClipboard>
#include <QTextStream>
#include <QStandardPaths>
#include <QDir>

#include "DataModels.h"
#include "StyleSheet.h"
#include "DashboardWidget.h"
#include "AccountsTable.h"
#include "GameLibraryWidget.h"
#include "AccountDetailWidget.h"
#include "ChartsWidget.h"
#include "WorkerThread.h"
#include "ProxyManager.h"
#include "ComboParser.h"
#include "ConfigManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupConnections();
    void loadSettings();
    void saveSettings();
    void applyTheme(const QString& theme);

    // Actions
    void onLoadCombo();
    void onStartChecking();
    void onPauseChecking();
    void onStopChecking();
    void onSaveHits();
    void onExportSelected();
    void onCopySelected();
    void onViewGameLibrary(const QString& steamId);
    void onAccountSelected(const AccountResult& result);
    void onAccountChecked(const AccountResult& result);
    void onStatsUpdated(const CheckerStats& stats);
    void onFinished(int total, int hits, int bad, int errors);
    void onLogMessage(const QString& msg, const QString& level);
    void onFilterChanged(const QString& text);
    void onStatusFilterChanged(int index);
    void onTabChanged(int index);
    void onSettingsClicked();
    void onThemeChanged(const QString& theme);

    // Helpers
    void updateWindowTitle();
    void setUIEnabled(bool checking);
    QString getHitsFilePath() const;

    // UI Components
    QWidget* m_centralWidget = nullptr;
    QSplitter* m_mainSplitter = nullptr;
    QWidget* m_leftPanel = nullptr;
    QWidget* m_rightPanel = nullptr;

    // Toolbar
    QLineEdit* m_searchEdit = nullptr;
    QComboBox* m_statusFilter = nullptr;
    QPushButton* m_loadComboBtn = nullptr;
    QPushButton* m_startBtn = nullptr;
    QPushButton* m_pauseBtn = nullptr;
    QPushButton* m_stopBtn = nullptr;
    QPushButton* m_saveHitsBtn = nullptr;
    QPushButton* m_settingsBtn = nullptr;

    // Left panel - tabs
    QTabWidget* m_leftTabs = nullptr;
    DashboardWidget* m_dashboard = nullptr;
    AccountsTable* m_accountsTable = nullptr;
    ChartsWidget* m_charts = nullptr;

    // Right panel - detail tabs
    QTabWidget* m_rightTabs = nullptr;
    AccountDetailWidget* m_detailWidget = nullptr;
    GameLibraryWidget* m_gameLibrary = nullptr;

    // Worker
    WorkerThread* m_worker = nullptr;
    ProxyManager* m_proxyManager = nullptr;
    AppSettings m_settings;

    // State
    QList<ComboEntry> m_combos;
    bool m_isChecking = false;
    QTimer* m_elapsedTimer = nullptr;
    qint64 m_startTime = 0;

    // Status bar
    QLabel* m_statusLabel = nullptr;
    QLabel* m_proxyStatusLabel = nullptr;
    QLabel* m_elapsedLabel = nullptr;
};

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Steam Checker v2.0");
    resize(1600, 900);
    setMinimumSize(1200, 700);

    m_proxyManager = new ProxyManager(this);
    m_worker = new WorkerThread(this);
    m_settings = ConfigManager::instance().settings();

    setupUI();
    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    setupConnections();
    loadSettings();
    applyTheme(m_settings.theme);
}

MainWindow::~MainWindow() {
    saveSettings();
    if (m_worker && m_worker->isRunning()) {
        m_worker->stop();
        m_worker->wait(3000);
    }
}

void MainWindow::setupUI() {
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    auto* mainLayout = new QHBoxLayout(m_centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    m_mainSplitter = new QSplitter(Qt::Horizontal);
    mainLayout->addWidget(m_mainSplitter);

    // ===== LEFT PANEL =====
    m_leftPanel = new QWidget();
    m_leftPanel->setMinimumWidth(800);
    auto* leftLayout = new QVBoxLayout(m_leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(0);

    m_leftTabs = new QTabWidget();
    m_leftTabs->setTabPosition(QTabWidget::North);
    m_leftTabs->setDocumentMode(true);

    // Dashboard tab
    m_dashboard = new DashboardWidget();
    m_leftTabs->addTab(m_dashboard, "📊  Dashboard");

    // Accounts tab
    m_accountsTable = new AccountsTable();
    m_leftTabs->addTab(m_accountsTable, "📋  Accounts");

    // Charts tab
    m_charts = new ChartsWidget();
    m_leftTabs->addTab(m_charts, "📈  Analytics");

    leftLayout->addWidget(m_leftTabs);

    // ===== RIGHT PANEL =====
    m_rightPanel = new QWidget();
    m_rightPanel->setMinimumWidth(380);
    m_rightPanel->setMaximumWidth(500);
    auto* rightLayout = new QVBoxLayout(m_rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    m_rightTabs = new QTabWidget();
    m_rightTabs->setTabPosition(QTabWidget::North);
    m_rightTabs->setDocumentMode(true);

    m_detailWidget = new AccountDetailWidget();
    m_rightTabs->addTab(m_detailWidget, "📄  Details");

    m_gameLibrary = new GameLibraryWidget();
    m_rightTabs->addTab(m_gameLibrary, "🎮  Games");

    rightLayout->addWidget(m_rightTabs);

    m_mainSplitter->addWidget(m_leftPanel);
    m_mainSplitter->addWidget(m_rightPanel);
    m_mainSplitter->setStretchFactor(0, 3);
    m_mainSplitter->setStretchFactor(1, 1);
    m_mainSplitter->setSizes({1100, 400});

    // Elapsed timer
    m_elapsedTimer = new QTimer(this);
    m_elapsedTimer->setInterval(1000);
    connect(m_elapsedTimer, &QTimer::timeout, [this]() {
        if (m_isChecking && m_startTime > 0) {
            qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_startTime;
            qint64 sec = elapsed / 1000;
            qint64 h = sec / 3600;
            qint64 m = (sec % 3600) / 60;
            qint64 s = sec % 60;
            m_elapsedLabel->setText(QString("⏱ %1h %2m %3s").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0')));
        }
    });
}

void MainWindow::setupMenuBar() {
    auto* fileMenu = menuBar()->addMenu("&File");
    auto* loadAction = fileMenu->addAction("📂  Load Combo File...", this, &MainWindow::onLoadCombo);
    loadAction->setShortcut(QKeySequence::Open);
    fileMenu->addSeparator();
    auto* saveHitsAction = fileMenu->addAction("💾  Save Hits...", this, &MainWindow::onSaveHits);
    saveHitsAction->setShortcut(QKeySequence::Save);
    fileMenu->addSeparator();
    fileMenu->addAction("❌  Exit", this, &QWidget::close)->setShortcut(QKeySequence::Quit);

    auto* editMenu = menuBar()->addMenu("&Edit");
    editMenu->addAction("📋  Copy Selected", this, &MainWindow::onCopySelected)->setShortcut(QKeySequence::Copy);
    editMenu->addAction("📤  Export Selected...", this, &MainWindow::onExportSelected);
    editMenu->addSeparator();
    editMenu->addAction("⚙️  Settings...", this, &MainWindow::onSettingsClicked)->setShortcut(QKeySequence::Preferences);

    auto* viewMenu = menuBar()->addMenu("&View");
    auto* themeMenu = viewMenu->addMenu("🎨  Theme");
    QActionGroup* themeGroup = new QActionGroup(this);
    themeGroup->setExclusive(true);
    for (const QString& theme : {"dark", "steam", "light"}) {
        auto* act = themeMenu->addAction(theme[0].toUpper() + theme.mid(1));
        act->setCheckable(true);
        act->setData(theme);
        act->setChecked(theme == m_settings.theme);
        themeGroup->addAction(act);
        connect(act, &QAction::triggered, this, [this, theme](){ onThemeChanged(theme); });
    }

    auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("📖  GitHub Repository", [](){
        QDesktopServices::openUrl(QUrl("https://github.com/sha6674/steam-or-smt"));
    });
    helpMenu->addAction("ℹ️  About", [](){
        QMessageBox::about(nullptr, "Steam Checker v2.0",
            "Steam Account Checker with Game Library\n\n"
            "Built with Qt6 • OpenSSL • C++20\n\n"
            "Features:\n"
            "• Multi-threaded checking\n"
            "• Proxy rotation (HTTP/SOCKS)\n"
            "• Game library & playtime\n"
            "• VAC/Trade ban detection\n"
            "• Steam Guard detection\n"
            "• Wallet balance\n"
            "• Session resume\n"
            "• Live analytics charts");
    });
}

void MainWindow::setupToolBar() {
    auto* toolbar = addToolBar("Main");
    toolbar->setMovable(false);
    toolbar->setIconSize(QSize(18, 18));
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    m_loadComboBtn = new QPushButton("📂 Load Combo");
    m_loadComboBtn->setToolTip("Load username:password combo file (Ctrl+O)");
    connect(m_loadComboBtn, &QPushButton::clicked, this, &MainWindow::onLoadCombo);
    toolbar->addWidget(m_loadComboBtn);

    toolbar->addSeparator();

    m_startBtn = new QPushButton("▶ Start");
    m_startBtn->setObjectName("primaryButton");
    m_startBtn->setToolTip("Start checking (F5)");
    m_startBtn->setEnabled(false);
    connect(m_startBtn, &QPushButton::clicked, this, &MainWindow::onStartChecking);
    toolbar->addWidget(m_startBtn);

    m_pauseBtn = new QPushButton("⏸ Pause");
    m_pauseBtn->setToolTip("Pause checking (F6)");
    m_pauseBtn->setEnabled(false);
    connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::onPauseChecking);
    toolbar->addWidget(m_pauseBtn);

    m_stopBtn = new QPushButton("⏹ Stop");
    m_stopBtn->setObjectName("dangerButton");
    m_stopBtn->setToolTip("Stop checking (F7)");
    m_stopBtn->setEnabled(false);
    connect(m_stopBtn, &QPushButton::clicked, this, &MainWindow::onStopChecking);
    toolbar->addWidget(m_stopBtn);

    toolbar->addSeparator();

    m_saveHitsBtn = new QPushButton("💾 Save Hits");
    m_saveHitsBtn->setObjectName("successButton");
    m_saveHitsBtn->setToolTip("Save hits to file (Ctrl+S)");
    m_saveHitsBtn->setEnabled(false);
    connect(m_saveHitsBtn, &QPushButton::clicked, this, &MainWindow::onSaveHits);
    toolbar->addWidget(m_saveHitsBtn);

    toolbar->addSeparator();

    // Search
    m_searchEdit = new QLineEdit();
    m_searchEdit->setPlaceholderText("🔍 Search accounts... (username, SteamID, country)");
    m_searchEdit->setMaximumWidth(300);
    m_searchEdit->setClearButtonEnabled(true);
    connect(m_searchEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    toolbar->addWidget(m_searchEdit);

    // Status filter
    m_statusFilter = new QComboBox();
    m_statusFilter->addItems({"All", "✅ Hits (Value)", "⚠️ Hits (No Value)", "🔒 Guarded (2FA)", "❌ Bad", "⚠️ Errors", "⏳ Checking"});
    m_statusFilter->setMaximumWidth(180);
    connect(m_statusFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onStatusFilterChanged);
    toolbar->addWidget(m_statusFilter);

    toolbar->addSeparator();

    m_settingsBtn = new QPushButton("⚙️ Settings");
    m_settingsBtn->setToolTip("Settings (Ctrl+,)");
    connect(m_settingsBtn, &QPushButton::clicked, this, &MainWindow::onSettingsClicked);
    toolbar->addWidget(m_settingsBtn);

    // Shortcuts
    new QShortcut(QKeySequence(Qt::Key_F5), this, SLOT(onStartChecking()));
    new QShortcut(QKeySequence(Qt::Key_F6), this, SLOT(onPauseChecking()));
    new QShortcut(QKeySequence(Qt::Key_F7), this, SLOT(onStopChecking()));
}

void MainWindow::setupStatusBar() {
    m_statusLabel = new QLabel("Ready");
    m_statusLabel->setMinimumWidth(200);
    statusBar()->addWidget(m_statusLabel);

    statusBar()->addPermanentWidget(new QLabel("  |  "));

    m_proxyStatusLabel = new QLabel("Proxy: Direct");
    m_proxyStatusLabel->setMinimumWidth(150);
    statusBar()->addPermanentWidget(m_proxyStatusLabel);

    statusBar()->addPermanentWidget(new QLabel("  |  "));

    m_elapsedLabel = new QLabel("⏱ 0h 0m 0s");
    m_elapsedLabel->setMinimumWidth(130);
    statusBar()->addPermanentWidget(m_elapsedLabel);
}

void MainWindow::setupConnections() {
    // Dashboard buttons
    connect(m_dashboard, &DashboardWidget::startClicked, this, &MainWindow::onStartChecking);
    connect(m_dashboard, &DashboardWidget::pauseClicked, this, &MainWindow::onPauseChecking);
    connect(m_dashboard, &DashboardWidget::stopClicked, this, &MainWindow::onStopChecking);

    // Worker signals
    connect(m_worker, &WorkerThread::accountChecked, this, &MainWindow::onAccountChecked);
    connect(m_worker, &WorkerThread::statsUpdated, this, &MainWindow::onStatsUpdated);
    connect(m_worker, &WorkerThread::finished, this, &MainWindow::onFinished);
    connect(m_worker, &WorkerThread::logMessage, this, &MainWindow::onLogMessage);
    connect(m_worker, &WorkerThread::progressUpdated, [this](int current, int total) {
        m_statusLabel->setText(QString("Checking %1 / %2").arg(current).arg(total));
    });

    // Accounts table
    connect(m_accountsTable, &AccountsTable::accountSelected, this, &MainWindow::onAccountSelected);
    connect(m_accountsTable, &AccountsTable::requestGameLibrary, this, &MainWindow::onViewGameLibrary);
    connect(m_accountsTable, &AccountsTable::copyAccount, this, [this](const AccountResult& r) {
        QApplication::clipboard()->setText(r.username + ":" + r.password);
        m_statusLabel->setText("Copied: " + r.username);
    });
    connect(m_accountsTable, &AccountsTable::exportSelected, this, &MainWindow::onExportSelected);

    // Game library
    connect(m_gameLibrary, &GameLibraryWidget::gameSelected, [this](const GameInfo& game) {
        m_statusLabel->setText(QString("Game: %1 (%2) - %3").arg(game.name).arg(game.appId).arg(game.formattedPlaytime()));
    });

    // Tab changes
    connect(m_leftTabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
}

void MainWindow::loadSettings() {
    ConfigManager& cfg = ConfigManager::instance();
    restoreGeometry(cfg.geometry());
    restoreState(cfg.state());

    m_settings = cfg.settings();
    m_dashboard->updateStats(CheckerStats{});  // Initialize
}

void MainWindow::saveSettings() {
    ConfigManager& cfg = ConfigManager::instance();
    cfg.saveGeometry(saveGeometry());
    cfg.saveState(saveState());
    cfg.setSettings(m_settings);
}

void MainWindow::applyTheme(const QString& theme) {
    QString qss = StyleSheet::getTheme(theme);
    qApp->setStyleSheet(qss);
    m_settings.theme = theme;
    ConfigManager::instance().setTheme(theme);
}

void MainWindow::onLoadCombo() {
    QString file = QFileDialog::getOpenFileName(this, "Load Combo File", m_settings.comboFilePath,
                                                 "Text Files (*.txt);;All Files (*)");
    if (file.isEmpty()) return;

    m_settings.comboFilePath = file;
    ConfigManager::instance().setComboFilePath(file);

    m_combos = ComboParser::parseFile(file);
    if (m_combos.isEmpty()) {
        QMessageBox::warning(this, "No Combos", "No valid username:password entries found in file.");
        return;
    }

    m_accountsTable->clearResults();
    m_dashboard->updateStats(CheckerStats{});
    m_charts->clear();

    m_startBtn->setEnabled(true);
    m_dashboard->setRunning(false);
    m_saveHitsBtn->setEnabled(false);

    m_statusLabel->setText(QString("Loaded %1 combos from %2").arg(m_combos.size()).arg(QFileInfo(file).fileName()));
    m_proxyStatusLabel->setText(QString("Proxy: %1").arg(m_proxyManager->currentProxyString()));
    updateWindowTitle();
}

void MainWindow::onStartChecking() {
    if (m_combos.isEmpty()) {
        QMessageBox::warning(this, "No Combos", "Please load a combo file first.");
        return;
    }
    if (m_isChecking) return;

    // Setup proxy
    if (m_settings.proxyMode == "list" && !m_settings.proxyListPath.isEmpty()) {
        m_proxyManager->loadFromFile(m_settings.proxyListPath);
        m_proxyManager->setMode(ProxyManager::Mode::List);
    } else if (m_settings.proxyMode == "single" && !m_settings.proxyUrl.isEmpty()) {
        ProxyEntry p = ProxyEntry::fromString(m_settings.proxyUrl);
        m_proxyManager->setSingleProxy(p);
        m_proxyManager->setMode(ProxyManager::Mode::Single);
    } else {
        m_proxyManager->setMode(ProxyManager::Mode::Direct);
    }

    m_isChecking = true;
    m_startTime = QDateTime::currentMSecsSinceEpoch();
    m_elapsedTimer->start();

    setUIEnabled(true);
    m_accountsTable->clearResults();
    m_charts->clear();

    m_worker->startChecking(m_combos, m_settings, m_proxyManager);

    m_statusLabel->setText("Checking started...");
    m_proxyStatusLabel->setText(QString("Proxy: %1").arg(m_proxyManager->currentProxyString()));
}

void MainWindow::onPauseChecking() {
    if (!m_worker) return;
    if (m_worker->isPaused()) {
        m_worker->resume();
        m_pauseBtn->setText("⏸ Pause");
        m_dashboard->setRunning(true);
        m_elapsedTimer->start();
    } else {
        m_worker->pause();
        m_pauseBtn->setText("▶ Resume");
        m_dashboard->setRunning(false);
        m_elapsedTimer->stop();
    }
}

void MainWindow::onStopChecking() {
    if (m_worker) m_worker->stop();
}

void MainWindow::onSaveHits() {
    if (m_accountsTable->getAllResults().isEmpty()) {
        QMessageBox::information(this, "No Hits", "No results to save.");
        return;
    }

    QString file = QFileDialog::getSaveFileName(this, "Save Hits", getHitsFilePath(),
                                                 "Text Files (*.txt);;All Files (*)");
    if (file.isEmpty()) return;

    QList<AccountResult> all = m_accountsTable->getAllResults();
    QList<ComboEntry> valueHits, noValueHits, guardedHits;

    for (const auto& r : all) {
        ComboEntry e{r.username, r.password};
        if (r.status == AccountResult::Status::Hit) {
            if (r.hasValue) valueHits.append(e);
            else noValueHits.append(e);
        } else if (r.status == AccountResult::Status::Guarded) {
            guardedHits.append(e);
        }
    }

    if (ComboParser::saveHits(file, valueHits, noValueHits, guardedHits)) {
        m_statusLabel->setText(QString("Saved hits to %1").arg(QFileInfo(file).fileName()));
    } else {
        QMessageBox::critical(this, "Error", "Failed to save hits file.");
    }
}

void MainWindow::onExportSelected() {
    QList<AccountResult> selected = m_accountsTable->getFilteredResults();
    if (selected.isEmpty()) return;

    QString file = QFileDialog::getSaveFileName(this, "Export Selected", 
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/export.txt",
        "Text Files (*.txt);;All Files (*)");
    if (file.isEmpty()) return;

    QFile f(file);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&f);
        for (const auto& r : selected) {
            out << r.username << ":" << r.password << "\n";
        }
        m_statusLabel->setText(QString("Exported %1 accounts").arg(selected.size()));
    }
}

void MainWindow::onCopySelected() {
    QList<AccountResult> selected = m_accountsTable->getFilteredResults();
    if (selected.isEmpty()) return;

    QStringList lines;
    for (const auto& r : selected) lines << r.username + ":" + r.password;
    QApplication::clipboard()->setText(lines.join("\n"));
    m_statusLabel->setText(QString("Copied %1 accounts").arg(selected.size()));
}

void MainWindow::onViewGameLibrary(const QString& steamId) {
    m_rightTabs->setCurrentWidget(m_gameLibrary);
    // Game library will be populated via onAccountSelected
}

void MainWindow::onAccountSelected(const AccountResult& result) {
    m_detailWidget->setAccount(result);
    if (result.status == AccountResult::Status::Hit && result.hasValue && !result.games.isEmpty()) {
        m_gameLibrary->setGames(result.games, result.username);
    } else {
        m_gameLibrary->clear();
    }
}

void MainWindow::onAccountChecked(const AccountResult& result) {
    m_accountsTable->addResult(result);
    m_charts->addDataPoint(m_worker->stats());

    // Auto-save hits if enabled
    if (m_settings.autoSaveHits && result.status == AccountResult::Status::Hit) {
        QString file = getHitsFilePath();
        QList<AccountResult> all = m_accountsTable->getAllResults();
        QList<ComboEntry> valueHits, noValueHits, guardedHits;
        for (const auto& r : all) {
            ComboEntry e{r.username, r.password};
            if (r.status == AccountResult::Status::Hit) {
                if (r.hasValue) valueHits.append(e);
                else noValueHits.append(e);
            } else if (r.status == AccountResult::Status::Guarded) {
                guardedHits.append(e);
            }
        }
        ComboParser::saveHits(file, valueHits, noValueHits, guardedHits);
    }

    // Update proxy status
    m_proxyStatusLabel->setText(QString("Proxy: %1").arg(m_proxyManager->currentProxyString()));
}

void MainWindow::onStatsUpdated(const CheckerStats& stats) {
    m_dashboard->updateStats(stats);
    m_charts->updateStats(stats);
    updateWindowTitle();
}

void MainWindow::onFinished(int total, int hits, int bad, int errors) {
    m_isChecking = false;
    m_elapsedTimer->stop();

    setUIEnabled(false);
    m_dashboard->setRunning(false);
    m_saveHitsBtn->setEnabled(hits > 0);

    int valueHits = 0, noValueHits = 0, guarded = 0;
    for (const auto& r : m_accountsTable->getAllResults()) {
        if (r.status == AccountResult::Status::Hit) {
            if (r.hasValue) valueHits++;
            else noValueHits++;
        } else if (r.status == AccountResult::Status::Guarded) guarded++;
    }

    m_statusLabel->setText(QString("Done! %1 checked • %2 value • %3 no-value • %4 guarded • %5 bad • %6 errors")
                               .arg(total).arg(valueHits).arg(noValueHits).arg(guarded).arg(bad).arg(errors));

    QMessageBox::information(this, "Checking Complete",
        QString("Finished checking %1 accounts\n\n"
                "✅ Hits (Value): %2\n"
                "⚠️ Hits (No Value): %3\n"
                "🔒 Guarded (2FA): %4\n"
                "❌ Bad: %5\n"
                "⚠️ Errors: %6")
            .arg(total).arg(valueHits).arg(noValueHits).arg(guarded).arg(bad).arg(errors));
}

void MainWindow::onLogMessage(const QString& msg, const QString& level) {
    QString prefix;
    if (level == "success") prefix = "✅ ";
    else if (level == "error") prefix = "❌ ";
    else if (level == "warning") prefix = "⚠️ ";
    else prefix = "ℹ️ ";
    m_statusLabel->setText(prefix + msg);
}

void MainWindow::onFilterChanged(const QString& text) {
    m_accountsTable->setFilter(text);
}

void MainWindow::onStatusFilterChanged(int index) {
    AccountResult::Status status = AccountResult::Status::Unknown;
    switch (index) {
        case 1: status = AccountResult::Status::Hit; break;
        case 2: status = AccountResult::Status::Hit; break; // Both hit types
        case 3: status = AccountResult::Status::Guarded; break;
        case 4: status = AccountResult::Status::Bad; break;
        case 5: status = AccountResult::Status::Error; break;
        case 6: status = AccountResult::Status::Checking; break;
        default: status = AccountResult::Status::Unknown;
    }
    m_accountsTable->setFilter(m_searchEdit->text(), status);
}

void MainWindow::onTabChanged(int index) {
    Q_UNUSED(index);
    // Could add tab-specific logic here
}

void MainWindow::onSettingsClicked() {
    // Simple inline settings dialog
    QDialog dlg(this);
    dlg.setWindowTitle("Settings");
    dlg.setMinimumWidth(450);
    auto* layout = new QVBoxLayout(&dlg);

    auto* tabs = new QTabWidget();

    // General tab
    auto* generalTab = new QWidget();
    auto* gLayout = new QFormLayout(generalTab);
    auto* workersSpin = new QSpinBox(); workersSpin->setRange(1, 500); workersSpin->setValue(m_settings.workerThreads);
    auto* timeoutSpin = new QSpinBox(); timeoutSpin->setRange(5, 120); timeoutSpin->setSuffix(" s"); timeoutSpin->setValue(m_settings.requestTimeout / 1000);
    auto* delaySpin = new QDoubleSpinBox(); delaySpin->setRange(0, 10); delaySpin->setSuffix(" s"); delaySpin->setSingleStep(0.1); delaySpin->setValue(m_settings.checkDelay);
    auto* showGamesCheck = new QCheckBox(); showGamesCheck->setChecked(m_settings.showGames);
    auto* maxGamesSpin = new QSpinBox(); maxGamesSpin->setRange(1, 500); maxGamesSpin->setValue(m_settings.maxGamesShown);
    auto* autoSaveCheck = new QCheckBox(); autoSaveCheck->setChecked(m_settings.autoSaveHits);
    auto* soundCheck = new QCheckBox(); soundCheck->setChecked(m_settings.playSoundOnHit);
    auto* themeCombo = new QComboBox(); themeCombo->addItems({"dark", "steam", "light"}); themeCombo->setCurrentText(m_settings.theme);

    gLayout->addRow("Worker Threads:", workersSpin);
    gLayout->addRow("Request Timeout:", timeoutSpin);
    gLayout->addRow("Check Delay:", delaySpin);
    gLayout->addRow("Show Games:", showGamesCheck);
    gLayout->addRow("Max Games Shown:", maxGamesSpin);
    gLayout->addRow("Auto-save Hits:", autoSaveCheck);
    gLayout->addRow("Play Sound on Hit:", soundCheck);
    gLayout->addRow("Theme:", themeCombo);
    tabs->addTab(generalTab, "General");

    // Proxy tab
    auto* proxyTab = new QWidget();
    auto* pLayout = new QFormLayout(proxyTab);
    auto* modeCombo = new QComboBox(); modeCombo->addItems({"direct", "single", "list"}); modeCombo->setCurrentText(m_settings.proxyMode);
    auto* urlEdit = new QLineEdit(); urlEdit->setText(m_settings.proxyUrl); urlEdit->setPlaceholderText("http://user:pass@host:port");
    auto* listEdit = new QLineEdit(); listEdit->setText(m_settings.proxyListPath);
    auto* browseListBtn = new QPushButton("Browse...");
    connect(browseListBtn, &QPushButton::clicked, [&](){
        QString f = QFileDialog::getOpenFileName(this, "Proxy List", "", "Text Files (*.txt)");
        if (!f.isEmpty()) listEdit->setText(f);
    });
    auto* listLayout = new QHBoxLayout(); listLayout->addWidget(listEdit); listLayout->addWidget(browseListBtn);

    pLayout->addRow("Proxy Mode:", modeCombo);
    pLayout->addRow("Proxy URL:", urlEdit);
    pLayout->addRow("Proxy List:", listLayout);
    tabs->addTab(proxyTab, "Proxy");

    // Paths tab
    auto* pathsTab = new QWidget();
    auto* paLayout = new QFormLayout(pathsTab);
    auto* comboEdit = new QLineEdit(); comboEdit->setText(m_settings.comboFilePath);
    auto* browseComboBtn = new QPushButton("Browse...");
    connect(browseComboBtn, &QPushButton::clicked, [&](){
        QString f = QFileDialog::getOpenFileName(this, "Combo File", "", "Text Files (*.txt)");
        if (!f.isEmpty()) comboEdit->setText(f);
    });
    auto* comboLayout = new QHBoxLayout(); comboLayout->addWidget(comboEdit); comboLayout->addWidget(browseComboBtn);

    auto* outputEdit = new QLineEdit(); outputEdit->setText(m_settings.outputDir);
    auto* browseOutputBtn = new QPushButton("Browse...");
    connect(browseOutputBtn, &QPushButton::clicked, [&](){
        QString f = QFileDialog::getExistingDirectory(this, "Output Directory", m_settings.outputDir);
        if (!f.isEmpty()) outputEdit->setText(f);
    });
    auto* outputLayout = new QHBoxLayout(); outputLayout->addWidget(outputEdit); outputLayout->addWidget(browseOutputBtn);

    paLayout->addRow("Default Combo:", comboLayout);
    paLayout->addRow("Output Directory:", outputLayout);
    tabs->addTab(pathsTab, "Paths");

    layout->addWidget(tabs);

    auto* btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Apply);
    connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(btnBox->button(QDialogButtonBox::Apply), &QPushButton::clicked, [&](){
        // Apply without closing
        m_settings.workerThreads = workersSpin->value();
        m_settings.requestTimeout = timeoutSpin->value() * 1000;
        m_settings.checkDelay = delaySpin->value();
        m_settings.showGames = showGamesCheck->isChecked();
        m_settings.maxGamesShown = maxGamesSpin->value();
        m_settings.autoSaveHits = autoSaveCheck->isChecked();
        m_settings.playSoundOnHit = soundCheck->isChecked();
        m_settings.proxyMode = modeCombo->currentText();
        m_settings.proxyUrl = urlEdit->text();
        m_settings.proxyListPath = listEdit->text();
        m_settings.comboFilePath = comboEdit->text();
        m_settings.outputDir = outputEdit->text();
        if (m_settings.theme != themeCombo->currentText()) {
            onThemeChanged(themeCombo->currentText());
        }
        ConfigManager::instance().setSettings(m_settings);
    });
    layout->addWidget(btnBox);

    if (dlg.exec() == QDialog::Accepted) {
        m_settings.workerThreads = workersSpin->value();
        m_settings.requestTimeout = timeoutSpin->value() * 1000;
        m_settings.checkDelay = delaySpin->value();
        m_settings.showGames = showGamesCheck->isChecked();
        m_settings.maxGamesShown = maxGamesSpin->value();
        m_settings.autoSaveHits = autoSaveCheck->isChecked();
        m_settings.playSoundOnHit = soundCheck->isChecked();
        m_settings.proxyMode = modeCombo->currentText();
        m_settings.proxyUrl = urlEdit->text();
        m_settings.proxyListPath = listEdit->text();
        m_settings.comboFilePath = comboEdit->text();
        m_settings.outputDir = outputEdit->text();
        if (m_settings.theme != themeCombo->currentText()) {
            onThemeChanged(themeCombo->currentText());
        }
        ConfigManager::instance().setSettings(m_settings);
    }
}

void MainWindow::onThemeChanged(const QString& theme) {
    applyTheme(theme);
}

void MainWindow::updateWindowTitle() {
    CheckerStats stats = m_worker->stats();
    setWindowTitle(QString("Steam Checker v2.0  •  %1/%2  •  %3 hits  •  %4 bad")
                       .arg(stats.checked).arg(stats.total)
                       .arg(stats.hits).arg(stats.bad));
}

void MainWindow::setUIEnabled(bool checking) {
    m_loadComboBtn->setEnabled(!checking);
    m_startBtn->setEnabled(!checking && !m_combos.isEmpty());
    m_pauseBtn->setEnabled(checking);
    m_stopBtn->setEnabled(checking);
    m_settingsBtn->setEnabled(!checking);
    m_searchEdit->setEnabled(true);
    m_statusFilter->setEnabled(true);

    if (checking) {
        m_startBtn->setText("▶ Running...");
    } else {
        m_startBtn->setText("▶ Start");
    }
}

QString MainWindow::getHitsFilePath() const {
    return m_settings.outputDir + "/hits_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".txt";
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (m_worker && m_worker->isRunning()) {
        auto reply = QMessageBox::question(this, "Checking in Progress",
            "Checking is still running. Stop and exit?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (reply == QMessageBox::Yes) {
            m_worker->stop();
            m_worker->wait(3000);
            saveSettings();
            event->accept();
        } else {
            event->ignore();
        }
    } else {
        saveSettings();
        event->accept();
    }
}

int main(int argc, char* argv[]) {
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QApplication app(argc, argv);
    app.setApplicationName("Steam Checker");
    app.setApplicationVersion("2.0");
    app.setOrganizationName("SteamChecker");
    app.setOrganizationDomain("steamchecker.app");

    // Set default font
    QFont font("Segoe UI", 9);
    font.setHintingPreference(QFont::PreferFullHinting);
    app.setFont(font);

    MainWindow window;
    window.show();

    return app.exec();
}

#include "main.moc"