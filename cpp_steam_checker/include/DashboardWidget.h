#pragma once

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QTimer>
#include "DataModels.h"

class DashboardWidget : public QWidget {
    Q_OBJECT
public:
    explicit DashboardWidget(QWidget* parent = nullptr);

    void updateStats(const CheckerStats& stats);
    void setRunning(bool running);

signals:
    void startClicked();
    void stopClicked();
    void pauseClicked();

private:
    void setupUI();
    void createStatCard(const QString& label, const QString& value, const QString& color, QWidget* parent, QGridLayout* layout, int row, int col);
    QString formatNumber(qint64 n) const;

    // Stat cards
    QLabel* m_totalLabel = nullptr;
    QLabel* m_checkedLabel = nullptr;
    QLabel* m_hitsLabel = nullptr;
    QLabel* m_hitsValueLabel = nullptr;
    QLabel* m_badLabel = nullptr;
    QLabel* m_errorsLabel = nullptr;
    QLabel* m_guardedLabel = nullptr;
    QLabel* m_cpmLabel = nullptr;
    QLabel* m_elapsedLabel = nullptr;
    QLabel* m_proxiesLabel = nullptr;
    QLabel* m_queueLabel = nullptr;

    // Progress
    QProgressBar* m_progressBar = nullptr;
    QLabel* m_progressLabel = nullptr;

    // Buttons
    QPushButton* m_startBtn = nullptr;
    QPushButton* m_pauseBtn = nullptr;
    QPushButton* m_stopBtn = nullptr;

    QTimer* m_elapsedTimer = nullptr;
    qint64 m_startTime = 0;
    bool m_running = false;
};
