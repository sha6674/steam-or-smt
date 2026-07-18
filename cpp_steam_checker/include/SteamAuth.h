#pragma once

#include <QString>
#include <QByteArray>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSslConfiguration>
#include <QEventLoop>
#include <QTimer>
#include <optional>
#include "DataModels.h"

class SteamAuth : public QObject {
    Q_OBJECT
public:
    explicit SteamAuth(QObject* parent = nullptr);
    ~SteamAuth() override;

    struct RsaKey {
        QString modHex;
        QString expHex;
        QString timestamp;
    };

    struct AuthResponse {
        enum class Type { Success, Invalid, Guarded, RateLimited, ServerError, Malformed, Empty };
        Type type = Type::Malformed;
        QString steamId;
        QString clientId;
        QString requestId;
        QString guardType;  // "None", "Email", "Mobile"
        QString errorMessage;
    };

    // Step 1: Get RSA public key for username
    std::optional<RsaKey> getRsaKey(const QString& username, const QString& proxyUrl = "");

    // Step 2: Encrypt password with RSA (PKCS#1 v1.5)
    static QByteArray rsaEncrypt(const QString& password, const QString& modHex, const QString& expHex);

    // Step 3: Begin auth session
    AuthResponse beginAuthSession(const QString& username, const QByteArray& encryptedPassword,
                                   const QString& timestamp, const QString& proxyUrl = "");

    // Step 4: Poll for access token
    std::optional<QString> pollAuthSession(const QString& clientId, const QString& requestId,
                                            const QString& proxyUrl = "");

    // Step 5: Get account details
    struct AccountDetails {
        int gameCount = 0;
        QList<GameInfo> games;
        int steamLevel = 0;
        QString personaName;
        QString country;
        int vacBans = 0;
        QString tradeBanState;
        bool limited = false;
        QString walletBalance;
    };

    std::optional<AccountDetails> getAccountDetails(const QString& steamId, const QString& accessToken,
                                                     const QString& proxyUrl = "");

    // Network configuration
    void setTimeout(int ms) { m_timeout = ms; }
    void setUserAgent(const QString& ua) { m_userAgent = ua; }

signals:
    void requestStarted(const QString& description);
    void requestFinished(const QString& description, bool success);
    void progressUpdated(int percent, const QString& message);

private:
    QNetworkAccessManager* m_nam = nullptr;
    int m_timeout = 20000;
    QString m_userAgent = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/124.0.0.0 Safari/537.36";
    QNetworkRequest createRequest(const QString& url, const QString& referer = "") const;
    QByteArray performRequest(QNetworkRequest request, const QByteArray& data = {}, bool isPost = false);
    QJsonObject parseJsonResponse(QNetworkReply* reply);
    std::optional<AuthResponse> classifyBeginAuthResponse(const QJsonObject& response, int httpStatus);
    QString buildProxyUrl(const QString& proxyUrl) const;
    void applyProxy(QNetworkRequest& request, const QString& proxyUrl) const;
};
