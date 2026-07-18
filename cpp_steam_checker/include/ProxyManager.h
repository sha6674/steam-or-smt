#pragma once

#include <QObject>
#include <QList>
#include <QMutex>
#include <QRandomGenerator>
#include "DataModels.h"

class ProxyManager : public QObject {
    Q_OBJECT
public:
    explicit ProxyManager(QObject* parent = nullptr);

    enum class Mode { Direct, Single, List };

    void setMode(Mode mode) { m_mode = mode; }
    Mode mode() const { return m_mode; }

    void setSingleProxy(const ProxyEntry& proxy) {
        QMutexLocker lock(&m_mutex);
        m_singleProxy = proxy;
        m_proxies.clear();
        if (proxy.isValid()) m_proxies.append(proxy);
    }

    void setProxyList(const QList<ProxyEntry>& proxies) {
        QMutexLocker lock(&m_mutex);
        m_proxies = proxies;
        m_index = 0;
    }

    bool loadFromFile(const QString& filePath);
    QList<ProxyEntry> proxies() const;
    int workingCount() const;
    int totalCount() const;

    std::optional<ProxyEntry> getNextProxy();
    void markProxyFailed(const ProxyEntry& proxy);
    void markProxySuccess(const ProxyEntry& proxy);

    QString currentProxyString() const;

signals:
    void proxyListChanged();
    void proxyStatusChanged(const ProxyEntry& proxy, bool working);

private:
    Mode m_mode = Mode::Direct;
    QList<ProxyEntry> m_proxies;
    ProxyEntry m_singleProxy;
    mutable QMutex m_mutex;
    int m_index = 0;
    QSet<QString> m_failedProxies;  // host:port of failed proxies
};
