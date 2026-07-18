#include "SteamAuth.h"
#include <QCryptographicHash>
#include <QRandomGenerator>
#include <QJsonDocument>
#include <QUrlQuery>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/err.h>
#include <openssl/bn.h>

SteamAuth::SteamAuth(QObject* parent) : QObject(parent) {
    m_nam = new QNetworkAccessManager(this);
    // Configure SSL to accept Steam's certificates
    QSslConfiguration sslConfig = QSslConfiguration::defaultConfiguration();
    sslConfig.setPeerVerifyMode(QSslSocket::VerifyPeer);
    sslConfig.setProtocol(QSsl::TlsV1_2OrLater);
    QSslConfiguration::setDefaultConfiguration(sslConfig);
}

SteamAuth::~SteamAuth() = default;

QNetworkRequest SteamAuth::createRequest(const QString& url, const QString& referer) const {
    QNetworkRequest request(QUrl(url));
    request.setRawHeader("User-Agent", m_userAgent.toUtf8());
    request.setRawHeader("Accept", "application/json, text/javascript, */*; q=0.01");
    request.setRawHeader("Accept-Language", "en-US,en;q=0.9");
    request.setRawHeader("Origin", "https://store.steampowered.com");
    request.setRawHeader("Referer", referer.isEmpty() ? "https://store.steampowered.com/login/" : referer.toUtf8());
    request.setRawHeader("Sec-Ch-Ua", "\"Google Chrome\";v=\"124\", \"Chromium\";v=\"124\", \"Not A(Brand\";v=\"24\"");
    request.setRawHeader("Sec-Ch-Ua-Mobile", "?0");
    request.setRawHeader("Sec-Ch-Ua-Platform", "\"Windows\"");
    request.setRawHeader("Sec-Fetch-Dest", "empty");
    request.setRawHeader("Sec-Fetch-Mode", "cors");
    request.setRawHeader("Sec-Fetch-Site", "same-site");
    request.setRawHeader("Priority", "u=1, i");
    return request;
}

QByteArray SteamAuth::performRequest(QNetworkRequest request, const QByteArray& data, bool isPost) {
    QEventLoop loop;
    QNetworkReply* reply = nullptr;

    if (isPost) {
        request.setRawHeader("Content-Type", "application/x-www-form-urlencoded");
        reply = m_nam->post(request, data);
    } else {
        reply = m_nam->get(request);
    }

    QTimer timer;
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, [reply, &loop]() {
        if (reply) reply->abort();
        loop.quit();
    });
    timer.start(m_timeout);

    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    timer.stop();

    if (reply->error() != QNetworkReply::NoError) {
        QByteArray error = reply->errorString().toUtf8();
        reply->deleteLater();
        return error;
    }

    QByteArray result = reply->readAll();
    reply->deleteLater();
    return result;
}

QJsonObject SteamAuth::parseJsonResponse(QNetworkReply* reply) {
    QByteArray data = reply->readAll();
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        return {};
    }
    return doc.object();
}

std::optional<SteamAuth::RsaKey> SteamAuth::getRsaKey(const QString& username, const QString& proxyUrl) {
    emit requestStarted("Getting RSA key");

    QUrl url("https://api.steampowered.com/IAuthenticationService/GetPasswordRSAPublicKey/v1/");
    QUrlQuery query;
    query.addQueryItem("origin", "https://store.steampowered.com");
    QJsonObject inputJson;
    inputJson["account_name"] = username;
    QJsonDocument doc(inputJson);
    query.addQueryItem("input_json", doc.toJson(QJsonDocument::Compact));
    url.setQuery(query);

    QNetworkRequest request = createRequest(url.toString(), "https://store.steampowered.com/login/");
    applyProxy(request, proxyUrl);

    QByteArray response = performRequest(request);
    QJsonParseError error;
    QJsonDocument doc2 = QJsonDocument::fromJson(response, &error);

    emit requestFinished("Getting RSA key", !response.isEmpty() && error.error == QJsonParseError::NoError);

    if (error.error != QJsonParseError::NoError || !doc2.isObject()) return std::nullopt;

    QJsonObject root = doc2.object();
    QJsonObject resp = root["response"].toObject();
    if (!resp.contains("publickey_mod") || !resp.contains("publickey_exp") || !resp.contains("timestamp")) {
        return std::nullopt;
    }

    RsaKey key;
    key.modHex = resp["publickey_mod"].toString();
    key.expHex = resp["publickey_exp"].toString();
    key.timestamp = resp["timestamp"].toString();
    return key;
}

QByteArray SteamAuth::rsaEncrypt(const QString& password, const QString& modHex, const QString& expHex) {
    // Convert hex strings to BIGNUM
    BIGNUM* mod = BN_new();
    BIGNUM* exp = BN_new();
    BN_hex2bn(&mod, modHex.toStdString().c_str());
    BN_hex2bn(&exp, expHex.toStdString().c_str());

    // Create RSA structure
    RSA* rsa = RSA_new();
    RSA_set0_key(rsa, mod, exp, nullptr);

    int keyLen = RSA_size(rsa);
    QByteArray passwordBytes = password.toUtf8();

    if (passwordBytes.size() > keyLen - 11) {
        RSA_free(rsa);
        return {};
    }

    // PKCS#1 v1.5 padding
    QByteArray padded(keyLen, 0);
    padded[0] = 0x00;
    padded[1] = 0x02;

    // Fill with random non-zero bytes
    int psLen = keyLen - 3 - passwordBytes.size();
    for (int i = 2; i < 2 + psLen; ++i) {
        char byte = 0;
        while (byte == 0) {
            byte = static_cast<char>(QRandomGenerator::global()->generate() & 0xFF);
        }
        padded[i] = byte;
    }
    padded[2 + psLen] = 0x00;
    memcpy(padded.data() + 3 + psLen, passwordBytes.constData(), passwordBytes.size());

    // Encrypt: c = m^e mod n
    QByteArray encrypted(keyLen, 0);
    int result = RSA_public_encrypt(keyLen,
                                     reinterpret_cast<const unsigned char*>(padded.constData()),
                                     reinterpret_cast<unsigned char*>(encrypted.data()),
                                     rsa,
                                     RSA_PKCS1_PADDING);

    RSA_free(rsa);

    if (result <= 0) return {};

    // Base64 encode
    return encrypted.toBase64();
}

SteamAuth::AuthResponse SteamAuth::beginAuthSession(const QString& username, const QByteArray& encryptedPassword,
                                                     const QString& timestamp, const QString& proxyUrl) {
    emit requestStarted("Beginning auth session");

    QUrl url("https://api.steampowered.com/IAuthenticationService/BeginAuthSessionViaCredentials/v1/");
    QUrlQuery query;
    QJsonObject payload;
    payload["device_friendly_name"] = m_userAgent;
    payload["account_name"] = username;
    payload["encrypted_password"] = QString(encryptedPassword);
    payload["encryption_timestamp"] = timestamp;
    payload["remember_login"] = true;
    payload["persistence"] = "1";
    payload["platform_type"] = 2;
    payload["website_id"] = "Store";
    QJsonDocument doc(payload);
    query.addQueryItem("input_json", doc.toJson(QJsonDocument::Compact));
    url.setQuery(query);

    QNetworkRequest request = createRequest(url.toString(), "https://store.steampowered.com/login/");
    applyProxy(request, proxyUrl);

    QByteArray postData = query.toString(QUrl::FullyEncoded).mid(url.toString().length() + 1).toUtf8();
    QByteArray response = performRequest(request, postData, true);

    QJsonParseError error;
    QJsonDocument doc2 = QJsonDocument::fromJson(response, &error);

    emit requestFinished("Beginning auth session", !response.isEmpty() && error.error == QJsonParseError::NoError);

    AuthResponse result;
    if (error.error != QJsonParseError::NoError || !doc2.isObject()) {
        result.type = AuthResponse::Type::Malformed;
        result.errorMessage = "Invalid JSON response";
        return result;
    }

    return classifyBeginAuthResponse(doc2.object(), 200);  // HTTP status not easily available here
}

std::optional<SteamAuth::AuthResponse> SteamAuth::classifyBeginAuthResponse(const QJsonObject& body, int httpStatus) {
    AuthResponse result;

    if (httpStatus == 429) {
        result.type = AuthResponse::Type::RateLimited;
        result.errorMessage = "Rate limited (HTTP 429)";
        return result;
    }
    if (httpStatus >= 500) {
        result.type = AuthResponse::Type::ServerError;
        result.errorMessage = QString("Server error (HTTP %1)").arg(httpStatus);
        return result;
    }

    if (!body.contains("response")) {
        result.type = AuthResponse::Type::Empty;
        result.errorMessage = "Missing 'response' key";
        return result;
    }

    QJsonObject resp = body["response"].toObject();
    if (resp.isEmpty()) {
        // Check EResult from headers would be ideal but we don't have easy access
        result.type = AuthResponse::Type::Invalid;
        result.errorMessage = "Empty response";
        return result;
    }

    int eresult = resp["eresult"].toInt(0);
    if (eresult == 5 || eresult == 18) {  // Invalid password / Account not found
        result.type = AuthResponse::Type::Invalid;
        result.errorMessage = eresult == 5 ? "Invalid password" : "Account not found";
        return result;
    }
    if (eresult == 84) {  // Rate limited
        result.type = AuthResponse::Type::RateLimited;
        result.errorMessage = "Rate limited (EResult 84)";
        return result;
    }

    if (!resp.contains("client_id")) {
        if (resp.contains("interval") && resp["interval"].toInt() > 5) {
            result.type = AuthResponse::Type::RateLimited;
            result.errorMessage = QString("Rate limited (interval=%1)").arg(resp["interval"].toInt());
            return result;
        }
        result.type = AuthResponse::Type::Malformed;
        result.errorMessage = "No client_id in response";
        return result;
    }

    // Success - extract data
    result.steamId = resp["steamid"].toString();
    result.clientId = resp["client_id"].toString();
    result.requestId = resp["request_id"].toString();

    // Check for Steam Guard
    QJsonArray confirmations = resp["allowed_confirmations"].toArray();
    bool hasGuard = false;
    for (const auto& v : confirmations) {
        QJsonObject c = v.toObject();
        int type = c["confirmation_type"].toInt(0);
        if (type == 2) {  // Email
            hasGuard = true;
            result.guardType = "Email";
            break;
        } else if (type == 3 || type == 4) {  // Mobile/Device
            hasGuard = true;
            result.guardType = "Mobile";
            break;
        }
    }

    if (hasGuard) {
        result.type = AuthResponse::Type::Guarded;
    } else {
        result.type = AuthResponse::Type::Success;
    }

    return result;
}

std::optional<QString> SteamAuth::pollAuthSession(const QString& clientId, const QString& requestId,
                                                   const QString& proxyUrl) {
    emit requestStarted("Polling for access token");

    QUrl url("https://api.steampowered.com/IAuthenticationService/PollAuthSessionStatus/v1/");
    QUrlQuery query;
    QJsonObject payload;
    payload["client_id"] = clientId;
    payload["request_id"] = requestId;
    QJsonDocument doc(payload);
    query.addQueryItem("input_json", doc.toJson(QJsonDocument::Compact));
    url.setQuery(query);

    QNetworkRequest request = createRequest(url.toString(), "https://store.steampowered.com/login/");
    applyProxy(request, proxyUrl);

    const int maxPolls = 3;
    const int pollDelay = 2000;

    for (int attempt = 0; attempt < maxPolls; ++attempt) {
        QByteArray postData = query.toString(QUrl::FullyEncoded).mid(url.toString().length() + 1).toUtf8();
        QByteArray response = performRequest(request, postData, true);

        QJsonParseError error;
        QJsonDocument doc2 = QJsonDocument::fromJson(response, &error);

        if (error.error == QJsonParseError::NoError && doc2.isObject()) {
            QJsonObject resp = doc2.object()["response"].toObject();
            QString token = resp["access_token"].toString();
            if (!token.isEmpty()) {
                emit requestFinished("Polling for access token", true);
                return token;
            }
        }

        if (attempt < maxPolls - 1) {
            QThread::msleep(pollDelay);
        }
    }

    emit requestFinished("Polling for access token", false);
    return std::nullopt;
}

std::optional<SteamAuth::AccountDetails> SteamAuth::getAccountDetails(const QString& steamId,
                                                                       const QString& accessToken,
                                                                       const QString& proxyUrl) {
    AccountDetails details;

    // 1. Get owned games
    emit requestStarted("Fetching game library");
    {
        QUrl url("https://api.steampowered.com/IPlayerService/GetOwnedGames/v1/");
        QUrlQuery query;
        query.addQueryItem("access_token", accessToken);
        query.addQueryItem("steamid", steamId);
        query.addQueryItem("include_appinfo", "true");
        query.addQueryItem("include_played_free_games", "false");
        url.setQuery(query);

        QNetworkRequest request = createRequest(url.toString());
        applyProxy(request, proxyUrl);

        QByteArray response = performRequest(request);
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(response, &error);

        emit requestFinished("Fetching game library", error.error == QJsonParseError::NoError);

        if (error.error == QJsonParseError::NoError && doc.isObject()) {
            QJsonObject resp = doc.object()["response"].toObject();
            details.gameCount = resp["game_count"].toInt(0);
            QJsonArray gamesArr = resp["games"].toArray();
            for (const auto& v : gamesArr) {
                QJsonObject g = v.toObject();
                GameInfo gi;
                gi.appId = g["appid"].toInt();
                gi.name = g["name"].toString();
                gi.playtimeMinutes = g["playtime_forever"].toInt();
                if (g.contains("rtime_last_played")) {
                    gi.lastPlayed = QDateTime::fromSecsSinceEpoch(g["rtime_last_played"].toVariant().toLongLong())
                                        .toString(Qt::ISODate);
                }
                details.games.append(gi);
            }
            // Sort by playtime descending
            std::sort(details.games.begin(), details.games.end(),
                      [](const GameInfo& a, const GameInfo& b) {
                          return a.playtimeMinutes > b.playtimeMinutes;
                      });
        }
    }

    // 2. Get Steam Level
    emit requestStarted("Fetching Steam level");
    {
        QUrl url("https://api.steampowered.com/IPlayerService/GetSteamLevel/v1/");
        QUrlQuery query;
        query.addQueryItem("access_token", accessToken);
        query.addQueryItem("steamid", steamId);
        url.setQuery(query);

        QNetworkRequest request = createRequest(url.toString());
        applyProxy(request, proxyUrl);

        QByteArray response = performRequest(request);
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(response, &error);

        emit requestFinished("Fetching Steam level", error.error == QJsonParseError::NoError);

        if (error.error == QJsonParseError::NoError && doc.isObject()) {
            details.steamLevel = doc.object()["response"].toObject()["player_level"].toInt(0);
        }
    }

    // 3. Get Player Summary (persona name, country)
    emit requestStarted("Fetching player summary");
    {
        QUrl url("https://api.steampowered.com/ISteamUser/GetPlayerSummaries/v2/");
        QUrlQuery query;
        query.addQueryItem("key", accessToken);
        query.addQueryItem("steamids", steamId);
        url.setQuery(query);

        QNetworkRequest request = createRequest(url.toString());
        applyProxy(request, proxyUrl);

        QByteArray response = performRequest(request);
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(response, &error);

        emit requestFinished("Fetching player summary", error.error == QJsonParseError::NoError);

        if (error.error == QJsonParseError::NoError && doc.isObject()) {
            QJsonArray players = doc.object()["response"].toObject()["players"].toArray();
            if (!players.isEmpty()) {
                QJsonObject p = players[0].toObject();
                details.personaName = p["personaname"].toString();
                details.country = p["loccountrycode"].toString().toUpper();
            }
        }
    }

    // 4. Get Player Bans (VAC, Trade)
    emit requestStarted("Fetching ban info");
    {
        QUrl url("https://api.steampowered.com/ISteamUser/GetPlayerBans/v1/");
        QUrlQuery query;
        query.addQueryItem("key", accessToken);
        query.addQueryItem("steamids", steamId);
        url.setQuery(query);

        QNetworkRequest request = createRequest(url.toString());
        applyProxy(request, proxyUrl);

        QByteArray response = performRequest(request);
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(response, &error);

        emit requestFinished("Fetching ban info", error.error == QJsonParseError::NoError);

        if (error.error == QJsonParseError::NoError && doc.isObject()) {
            QJsonArray players = doc.object()["response"].toObject()["players"].toArray();
            if (!players.isEmpty()) {
                QJsonObject p = players[0].toObject();
                details.vacBans = p["NumberOfVACBans"].toInt(0);
                QString econBan = p["EconomyBan"].toString();
                details.tradeBanState = (econBan == "none") ? "none" : econBan.toLower();
            }
        }
    }

    // 5. Get Wallet Balance (requires store.steampowered.com cookie)
    // This is more complex - we'd need to use the steamLoginSecure cookie
    // For now, we'll skip this or implement a simplified version
    details.walletBalance = "N/A";
    details.limited = (details.steamLevel == 0 && details.gameCount == 0);

    // Mark notable games
    static const QSet<quint32> notableAppIds = {
        730, 570, 440, 578080, 252490, 1172470, 1245620, 1091500, 292030,
        1938090, 359550, 381210, 311210, 218620, 346110, 413150, 49520,
        105600, 400, 620
    };
    for (auto& g : details.games) {
        if (notableAppIds.contains(g.appId)) g.isNotable = true;
    }

    return details;
}

void SteamAuth::applyProxy(QNetworkRequest& request, const QString& proxyUrl) const {
    if (proxyUrl.isEmpty()) return;

    QUrl proxy(proxyUrl);
    if (!proxy.isValid()) return;

    // Qt's network proxy support is per-application or per-QNetworkAccessManager
    // For per-request proxy, we'd need a custom QNetworkAccessManager or use setProxy
    // For simplicity, we'll set it on the manager (affects all requests)
    // In a real app, you'd create separate managers per thread with different proxies
    QNetworkProxy netProxy;
    if (proxy.scheme() == "socks5") netProxy.setType(QNetworkProxy::Socks5Proxy);
    else if (proxy.scheme() == "socks4") netProxy.setType(QNetworkProxy::Socks4Proxy);
    else netProxy.setType(QNetworkProxy::HttpProxy);

    netProxy.setHostName(proxy.host());
    netProxy.setPort(proxy.port());
    if (!proxy.userName().isEmpty()) {
        netProxy.setUser(proxy.userName());
        netProxy.setPassword(proxy.password());
    }

    m_nam->setProxy(netProxy);
}