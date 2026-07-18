#pragma once

#include <QObject>
#include <QRunnable>
#include <QThreadPool>
#include <QMutex>
#include <QWaitCondition>
#include <QAtomicInt>
#include "DataModels.h"
#include "SteamAuth.h"
#include "ProxyManager.h"

class WorkerThread : public QObject {
    Q_OBJECT
public:
    explicit WorkerThread(QObject* parent = nullptr);
    ~WorkerThread() override;

    void startChecking(const QList<ComboEntry>& combos,
                       const AppSettings& settings,
                       ProxyManager* proxyManager);
    void stop();
    void pause();
    void resume();

    bool isRunning() const { return m_running.loadAcquire(); }
    bool isPaused() const { return m_paused.loadAcquire(); }

    // Statistics
    CheckerStats stats() const;

signals:
    void accountChecked(const AccountResult& result);
    void statsUpdated(const CheckerStats& stats);
    void finished(int totalChecked, int hits, int bad, int errors);
    void logMessage(const QString& message, const QString& level);  // level: info, warning, error, success
    void progressUpdated(int current, int total);

private:
    struct WorkerData {
        ComboEntry combo;
        AppSettings settings;
        ProxyManager* proxyManager;
        SteamAuth* auth;
        WorkerThread* parent;
        int index;
        int total;
    };

    static void processAccount(WorkerData* data);

    QThreadPool m_pool;
    QList<ComboEntry> m_combos;
    AppSettings m_settings;
    ProxyManager* m_proxyManager = nullptr;
    SteamAuth* m_auth = nullptr;

    QAtomicInt m_running{false};
    QAtomicInt m_paused{false};
    QAtomicInt m_stopRequested{false};
    QMutex m_statsMutex;
    CheckerStats m_stats;
    QList<AccountResult> m_results;
    QWaitCondition m_pauseCondition;
    QMutex m_pauseMutex;
};

class AccountCheckTask : public QRunnable {
public:
    AccountCheckTask(WorkerThread::WorkerData* data) : m_data(data) {}
    void run() override { WorkerThread::processAccount(m_data); }
private:
    WorkerThread::WorkerData* m_data;
};
