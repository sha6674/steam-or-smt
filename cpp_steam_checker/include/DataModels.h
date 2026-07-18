#pragma once

#include <QString>
#include <QList>
#include <QJsonObject>
#include <QDateTime>
#include <QMetaType>

// Forward declarations
class QJsonObject;

// Game information from Steam API
struct GameInfo {
    quint32 appId = 0;
    QString name;
    qint32 playtimeMinutes = 0;  // playtime_forever
    QString lastPlayed;           // ISO date string
    bool isNotable = false;

    QString formattedPlaytime() const {
        if (playtimeMinutes == 0) return "Never played";
        if (playtimeMinutes < 60) return QString("%1m").arg(playtimeMinutes);
        int hours = playtimeMinutes / 60;
        int mins = playtimeMinutes % 60;
        if (hours >= 1000) return QString("%1h").arg(hours);
        return QString("%1h %2m").arg(hours).arg(mins);
    }

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["appId"] = static_cast<qint64>(appId);
        obj["name"] = name;
        obj["playtimeMinutes"] = playtimeMinutes;
        obj["lastPlayed"] = lastPlayed;
        obj["isNotable"] = isNotable;
        return obj;
    }

    static GameInfo fromJson(const QJsonObject& obj) {
        GameInfo g;
        g.appId = obj["appId"].toInt();
        g.name = obj["name"].toString();
        g.playtimeMinutes = obj["playtimeMinutes"].toInt();
        g.lastPlayed = obj["lastPlayed"].toString();
        g.isNotable = obj["isNotable"].toBool();
        return g;
    }
};

// Steam account check result
struct AccountResult {
    enum class Status { Unknown, Checking, Hit, Bad, Error, Guarded };

    QString username;
    QString password;
    QString proxyUsed;
    Status status = Status::Unknown;
    QString errorReason;
    qint64 elapsedMs = 0;

    // Hit data
    QString steamId;
    QString personaName;
    QString country;
    int steamLevel = 0;
    int gameCount = 0;
    QList<GameInfo> games;
    QList<GameInfo> notableGames;
    int vacBans = 0;
    QString tradeBanState;  // "none", "probation", "banned"
    bool limited = false;
    QString guardType;      // "None", "Email", "Mobile"
    bool hasValue = false;
    QString walletBalance;  // e.g., "$12.34"
    QDateTime checkTime;

    QString statusString() const {
        switch (status) {
            case Status::Hit: return hasValue ? "HIT (Value)" : "HIT (No Value)";
            case Status::Bad: return "BAD";
            case Status::Error: return "ERROR";
            case Status::Guarded: return "GUARDED";
            case Status::Checking: return "CHECKING...";
            default: return "UNKNOWN";
        }
    }

    QString statusColor() const {
        switch (status) {
            case Status::Hit: return hasValue ? "#00FF88" : "#FFAA00";
            case Status::Bad: return "#FF4444";
            case Status::Error: return "#FF8800";
            case Status::Guarded: return "#00AAFF";
            case Status::Checking: return "#8888FF";
            default: return "#888888";
        }
    }

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["username"] = username;
        obj["password"] = password;
        obj["proxyUsed"] = proxyUsed;
        obj["status"] = static_cast<int>(status);
        obj["errorReason"] = errorReason;
        obj["elapsedMs"] = elapsedMs;
        obj["steamId"] = steamId;
        obj["personaName"] = personaName;
        obj["country"] = country;
        obj["steamLevel"] = steamLevel;
        obj["gameCount"] = gameCount;
        obj["vacBans"] = vacBans;
        obj["tradeBanState"] = tradeBanState;
        obj["limited"] = limited;
        obj["guardType"] = guardType;
        obj["hasValue"] = hasValue;
        obj["walletBalance"] = walletBalance;
        obj["checkTime"] = checkTime.toString(Qt::ISODate);

        QJsonArray gamesArr;
        for (const auto& g : games) gamesArr.append(g.toJson());
        obj["games"] = gamesArr;

        QJsonArray notableArr;
        for (const auto& g : notableGames) notableArr.append(g.toJson());
        obj["notableGames"] = notableArr;

        return obj;
    }

    static AccountResult fromJson(const QJsonObject& obj) {
        AccountResult r;
        r.username = obj["username"].toString();
        r.password = obj["password"].toString();
        r.proxyUsed = obj["proxyUsed"].toString();
        r.status = static_cast<Status>(obj["status"].toInt());
        r.errorReason = obj["errorReason"].toString();
        r.elapsedMs = obj["elapsedMs"].toVariant().toLongLong();
        r.steamId = obj["steamId"].toString();
        r.personaName = obj["personaName"].toString();
        r.country = obj["country"].toString();
        r.steamLevel = obj["steamLevel"].toInt();
        r.gameCount = obj["gameCount"].toInt();
        r.vacBans = obj["vacBans"].toInt();
        r.tradeBanState = obj["tradeBanState"].toString();
        r.limited = obj["limited"].toBool();
        r.guardType = obj["guardType"].toString();
        r.hasValue = obj["hasValue"].toBool();
        r.walletBalance = obj["walletBalance"].toString();
        r.checkTime = QDateTime::fromString(obj["checkTime"].toString(), Qt::ISODate);

        QJsonArray gamesArr = obj["games"].toArray();
        for (const auto& v : gamesArr) r.games.append(GameInfo::fromJson(v.toObject()));

        QJsonArray notableArr = obj["notableGames"].toArray();
        for (const auto& v : notableArr) r.notableGames.append(GameInfo::fromJson(v.toObject()));

        return r;
    }
};

// Combo entry (username:password)
struct ComboEntry {
    QString username;
    QString password;

    bool isValid() const { return !username.isEmpty() && !password.isEmpty(); }
    QString toString() const { return username + ":" + password; }
};

// Proxy entry
struct ProxyEntry {
    enum class Type { Http, Https, Socks4, Socks5 };
    Type type = Type::Http;
    QString host;
    quint16 port = 8080;
    QString username;
    QString password;
    bool isWorking = true;
    int failCount = 0;
    qint64 lastUsed = 0;
    qint64 avgLatencyMs = 0;

    QString toUrl() const {
        QString scheme;
        switch (type) {
            case Type::Http: scheme = "http"; break;
            case Type::Https: scheme = "https"; break;
            case Type::Socks4: scheme = "socks4"; break;
            case Type::Socks5: scheme = "socks5"; break;
        }
        if (!username.isEmpty()) {
            return QString("%1://%2:%3@%4:%5").arg(scheme, username, password, host, QString::number(port));
        }
        return QString("%1://%2:%3").arg(scheme, host, QString::number(port));
    }

    QString displayString() const {
        return QString("%1:%2").arg(host).arg(port);
    }

    static ProxyEntry fromString(const QString& str) {
        ProxyEntry p;
        QString s = str.trimmed();
        if (s.startsWith("http://")) { p.type = Type::Http; s.remove(0, 7); }
        else if (s.startsWith("https://")) { p.type = Type::Https; s.remove(0, 8); }
        else if (s.startsWith("socks4://")) { p.type = Type::Socks4; s.remove(0, 9); }
        else if (s.startsWith("socks5://")) { p.type = Type::Socks5; s.remove(0, 9); }
        else { p.type = Type::Http; }

        // user:pass@host:port or host:port
        if (s.contains('@')) {
            QString auth = s.section('@', 0, 0);
            QString hostPort = s.section('@', 1, 1);
            p.username = auth.section(':', 0, 0);
            p.password = auth.section(':', 1, 1);
            p.host = hostPort.section(':', 0, 0);
            p.port = hostPort.section(':', 1, 1).toUShort();
        } else {
            p.host = s.section(':', 0, 0);
            p.port = s.section(':', 1, 1).toUShort();
        }
        return p;
    }
};

// Statistics for dashboard
struct CheckerStats {
    qint64 total = 0;
    qint64 checked = 0;
    qint64 hits = 0;
    qint64 hitsWithValue = 0;
    qint64 bad = 0;
    qint64 errors = 0;
    qint64 guarded = 0;
    qint64 retries = 0;
    qint64 queueSize = 0;
    double cpm = 0.0;  // checks per minute
    qint64 elapsedMs = 0;
    qint64 proxiesTotal = 0;
    qint64 proxiesWorking = 0;

    QString formatTime(qint64 ms) const {
        qint64 sec = ms / 1000;
        qint64 h = sec / 3600;
        qint64 m = (sec % 3600) / 60;
        qint64 s = sec % 60;
        if (h > 0) return QString("%1h %2m %3s").arg(h).arg(m).arg(s);
        if (m > 0) return QString("%1m %2s").arg(m).arg(s);
        return QString("%1s").arg(s);
    }
};

// Application settings
struct AppSettings {
    int workerThreads = 10;
    int requestTimeout = 20;
    double checkDelay = 1.0;
    bool showGames = true;
    int maxGamesShown = 20;
    QString proxyMode = "direct";  // direct, single, list
    QString proxyUrl;
    QString proxyListPath;
    QString comboFilePath;
    QString outputDir = ".";
    bool autoSaveHits = true;
    bool playSoundOnHit = false;
    QString theme = "dark";  // dark, light, steam
};