#include "ProxyManager.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>

ProxyManager::ProxyManager(QObject* parent) : QObject(parent) {}

bool ProxyManager::loadFromFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return false;

    QList<ProxyEntry> proxies;
    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) continue;
        ProxyEntry p = ProxyEntry::fromString(line);
        if (p.host.isEmpty() || p.port == 0) continue;
        proxies.append(p);
    }

    if (!proxies.isEmpty()) {
        QMutexLocker lock(&m_mutex);
        m_proxies = proxies;
        m_index = 0;
        m_failedProxies.clear();
        emit proxyListChanged();
        return true;
    }
    return false;
}

QList<ProxyEntry> ProxyManager::proxies() const {
    QMutexLocker lock(&m_mutex);
    return m_proxies;
}

int ProxyManager::workingCount() const {
    QMutexLocker lock(&m_mutex);
    int count = 0;
    for (const auto& p : m_proxies) {
        if (p.isWorking && !m_failedProxies.contains(p.displayString())) count++;
    }
    return count;
}

int ProxyManager::totalCount() const {
    QMutexLocker lock(&m_mutex);
    return m_proxies.size();
}

std::optional<ProxyEntry> ProxyManager::getNextProxy() {
    QMutexLocker lock(&m_mutex);

    if (m_mode == Mode::Direct) {
        return std::nullopt;
    }

    if (m_mode == Mode::Single && m_singleProxy.isValid()) {
        return m_singleProxy;
    }

    if (m_proxies.isEmpty()) return std::nullopt;

    // Find next working proxy
    int attempts = 0;
    int startIndex = m_index;
    do {
        ProxyEntry p = m_proxies[m_index];
        m_index = (m_index + 1) % m_proxies.size();
        attempts++;

        if (p.isWorking && !m_failedProxies.contains(p.displayString())) {
            p.lastUsed = QDateTime::currentMSecsSinceEpoch();
            return p;
        }
    } while (attempts < m_proxies.size() && m_index != startIndex);

    // All proxies failed, return first anyway
    if (!m_proxies.isEmpty()) {
        ProxyEntry p = m_proxies[0];
        p.lastUsed = QDateTime::currentMSecsSinceEpoch();
        return p;
    }

    return std::nullopt;
}

void ProxyManager::markProxyFailed(const ProxyEntry& proxy) {
    QMutexLocker lock(&m_mutex);
    m_failedProxies.insert(proxy.displayString());

    // Update in list
    for (auto& p : m_proxies) {
        if (p.displayString() == proxy.displayString()) {
            p.isWorking = false;
            p.failCount++;
            break;
        }
    }
    emit proxyStatusChanged(proxy, false);
}

void ProxyManager::markProxySuccess(const ProxyEntry& proxy) {
    QMutexLocker lock(&m_mutex);
    m_failedProxies.remove(proxy.displayString());

    for (auto& p : m_proxies) {
        if (p.displayString() == proxy.displayString()) {
            p.isWorking = true;
            p.failCount = 0;
            break;
        }
    }
    emit proxyStatusChanged(proxy, true);
}

QString ProxyManager::currentProxyString() const {
    QMutexLocker lock(&m_mutex);
    if (m_mode == Mode::Direct) return "Direct";
    if (m_mode == Mode::Single && m_singleProxy.isValid()) return m_singleProxy.displayString();
    if (m_proxies.isEmpty()) return "No proxies";
    return QString("Rotating (%1 proxies)").arg(m_proxies.size());
}