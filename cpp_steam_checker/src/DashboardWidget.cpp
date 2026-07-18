#include "DashboardWidget.h"
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFrame>
#include <QPushButton>
#include <QTimer>
#include <QDateTime>

DashboardWidget::DashboardWidget(QWidget* parent) : QWidget(parent) {
    setupUI();
}

void DashboardWidget::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(16);
    mainLayout->setContentsMargins(16, 16, 16, 16);

    // Title
    auto* title = new QLabel("Dashboard");
    title->setStyleSheet("font-size: 24px; font-weight: 700; color: #E0E0E0; margin-bottom: 8px;");
    mainLayout->addWidget(title);

    // Stats grid
    auto* statsFrame = new QFrame();
    statsFrame->setObjectName("statCard");
    auto* statsLayout = new QGridLayout(statsFrame);
    statsLayout->setSpacing(16);
    statsLayout->setContentsMargins(20, 20, 20, 20);

    // Row 0
    createStatCard("Total", "0", "#8A8AAF", statsFrame, statsLayout, 0, 0);
    createStatCard("Checked", "0", "#1B6EFF", statsFrame, statsLayout, 0, 1);
    createStatCard("Hits (Value)", "0", "#20C060", statsFrame, statsLayout, 0, 2);
    createStatCard("Hits (No Value)", "0", "#FFAA00", statsFrame, statsLayout, 0, 3);

    // Row 1
    createStatCard("Bad", "0", "#FF4444", statsFrame, statsLayout, 1, 0);
    createStatCard("Guarded (2FA)", "0", "#00AAFF", statsFrame, statsLayout, 1, 1);
    createStatCard("Errors", "0", "#FF8800", statsFrame, statsLayout, 1, 2);
    createStatCard("CPM", "0", "#AA88FF", statsFrame, statsLayout, 1, 3);

    // Row 2
    createStatCard("Elapsed", "00:00:00", "#8A8AAF", statsFrame, statsLayout, 2, 0);
    createStatCard("Proxies", "0/0", "#1B6EFF", statsFrame, statsLayout, 2, 1);
    createStatCard("Queue", "0", "#FFAA00", statsFrame, statsLayout, 2, 2);
    createStatCard("Retries", "0", "#FF8800", statsFrame, statsLayout, 2, 3);

    mainLayout->addWidget(statsFrame);

    // Progress bar
    auto* progressFrame = new QFrame();
    progressFrame->setObjectName("statCard");
    auto* progressLayout = new QVBoxLayout(progressFrame);
    progressLayout->setContentsMargins(20, 16, 20, 16);
    progressLayout->setSpacing(8);

    auto* progressHeader = new QHBoxLayout();
    m_progressLabel = new QLabel("Progress: 0 / 0 (0%)");
    m_progressLabel->setStyleSheet("font-weight: 600; color: #B0B0D0;");
    progressHeader->addWidget(m_progressLabel);
    progressHeader->addStretch();
    progressLayout->addLayout(progressHeader);

    m_progressBar = new QProgressBar();
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);
    m_progressBar->setFormat("%p%");
    progressLayout->addWidget(m_progressBar);

    mainLayout->addWidget(progressFrame);

    // Control buttons
    auto* btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(12);

    m_startBtn = new QPushButton("▶ Start");
    m_startBtn->setObjectName("primaryButton");
    m_startBtn->setMinimumHeight(44);
    m_startBtn->setMinimumWidth(120);
    connect(m_startBtn, &QPushButton::clicked, this, &DashboardWidget::startClicked);

    m_pauseBtn = new QPushButton("⏸ Pause");
    m_pauseBtn->setMinimumHeight(44);
    m_pauseBtn->setMinimumWidth(120);
    m_pauseBtn->setEnabled(false);
    connect(m_pauseBtn, &QPushButton::clicked, this, &DashboardWidget::pauseClicked);

    m_stopBtn = new QPushButton("⏹ Stop");
    m_stopBtn->setObjectName("dangerButton");
    m_stopBtn->setMinimumHeight(44);
    m_stopBtn->setMinimumWidth(120);
    m_stopBtn->setEnabled(false);
    connect(m_stopBtn, &QPushButton::clicked, this, &DashboardWidget::stopClicked);

    btnLayout->addStretch();
    btnLayout->addWidget(m_startBtn);
    btnLayout->addWidget(m_pauseBtn);
    btnLayout->addWidget(m_stopBtn);
    btnLayout->addStretch();

    mainLayout->addLayout(btnLayout);
    mainLayout->addStretch();

    // Elapsed timer
    m_elapsedTimer = new QTimer(this);
    connect(m_elapsedTimer, &QTimer::timeout, [this]() {
        if (m_running && m_startTime > 0) {
            qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_startTime;
            m_elapsedLabel->setText(stats().formatTime(elapsed));
        }
    });
}

void DashboardWidget::createStatCard(const QString& label, const QString& value,
                                      const QString& color, QWidget* parent,
                                      QGridLayout* layout, int row, int col) {
    auto* card = new QFrame(parent);
    card->setObjectName("statCard");
    card->setMinimumHeight(80);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setSpacing(4);
    cardLayout->setContentsMargins(16, 12, 16, 12);

    auto* valueLabel = new QLabel(value);
    valueLabel->setObjectName("statValue");
    valueLabel->setStyleSheet(QString("color: %1;").arg(color));
    valueLabel->setAlignment(Qt::AlignCenter);

    auto* labelLabel = new QLabel(label);
    labelLabel->setObjectName("statLabel");
    labelLabel->setAlignment(Qt::AlignCenter);

    cardLayout->addWidget(valueLabel);
    cardLayout->addWidget(labelLabel);

    layout->addWidget(card, row, col);

    // Store pointers for updates
    if (label == "Total") m_totalLabel = valueLabel;
    else if (label == "Checked") m_checkedLabel = valueLabel;
    else if (label == "Hits (Value)") m_hitsLabel = valueLabel;
    else if (label == "Hits (No Value)") m_hitsValueLabel = valueLabel;
    else if (label == "Bad") m_badLabel = valueLabel;
    else if (label == "Guarded (2FA)") m_guardedLabel = valueLabel;
    else if (label == "Errors") m_errorsLabel = valueLabel;
    else if (label == "CPM") m_cpmLabel = valueLabel;
    else if (label == "Elapsed") m_elapsedLabel = valueLabel;
    else if (label == "Proxies") m_proxiesLabel = valueLabel;
    else if (label == "Queue") m_queueLabel = valueLabel;
}

void DashboardWidget::updateStats(const CheckerStats& stats) {
    m_totalLabel->setText(formatNumber(stats.total));
    m_checkedLabel->setText(formatNumber(stats.checked));
    m_hitsLabel->setText(formatNumber(stats.hitsWithValue));
    m_hitsValueLabel->setText(formatNumber(stats.hits - stats.hitsWithValue));
    m_badLabel->setText(formatNumber(stats.bad));
    m_guardedLabel->setText(formatNumber(stats.guarded));
    m_errorsLabel->setText(formatNumber(stats.errors));
    m_cpmLabel->setText(QString::number(stats.cpm, 'f', 1));
    m_proxiesLabel->setText(QString("%1/%2").arg(stats.proxiesWorking).arg(stats.proxiesTotal));
    m_queueLabel->setText(formatNumber(stats.queueSize));

    if (stats.total > 0) {
        int pct = (stats.checked * 100) / stats.total;
        m_progressBar->setValue(pct);
        m_progressLabel->setText(QString("Progress: %1 / %2 (%3%)")
                                     .arg(formatNumber(stats.checked))
                                     .arg(formatNumber(stats.total))
                                     .arg(pct));
    }
}

void DashboardWidget::setRunning(bool running) {
    m_running = running;
    m_startBtn->setEnabled(!running);
    m_pauseBtn->setEnabled(running);
    m_stopBtn->setEnabled(running);

    if (running) {
        m_startTime = QDateTime::currentMSecsSinceEpoch();
        m_elapsedTimer->start(1000);
        m_startBtn->setText("▶ Resume");
    } else {
        m_elapsedTimer->stop();
        m_startBtn->setText("▶ Start");
    }
}

QString DashboardWidget::formatNumber(qint64 n) const {
    if (n >= 1000000) return QString::number(n / 1000000.0, 'f', 1) + "M";
    if (n >= 1000) return QString::number(n / 1000.0, 'f', 1) + "K";
    return QString::number(n);
}

CheckerStats DashboardWidget::stats() const {
    CheckerStats s;
    s.elapsedMs = m_running && m_startTime > 0
        ? QDateTime::currentMSecsSinceEpoch() - m_startTime
        : 0;
    return s;
}