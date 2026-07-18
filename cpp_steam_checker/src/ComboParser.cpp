#include "ComboParser.h"
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QDateTime>

ComboParser::ComboParser(QObject* parent) : QObject(parent) {}

QList<ComboEntry> ComboParser::parseFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};

    QList<ComboEntry> combos;
    QTextStream in(&file);
    int lineNum = 0;
    while (!in.atEnd()) {
        QString line = in.readLine();
        lineNum++;
        if (auto entry = parseLine(line)) {
            combos.append(*entry);
        }
    }
    return combos;
}

QList<ComboEntry> ComboParser::parseText(const QString& text) {
    QList<ComboEntry> combos;
    QStringList lines = text.split('\n');
    for (const QString& line : lines) {
        if (auto entry = parseLine(line)) {
            combos.append(*entry);
        }
    }
    return combos;
}

std::optional<ComboEntry> ComboParser::parseLine(const QString& line) {
    QString trimmed = line.trimmed();
    if (trimmed.isEmpty() || trimmed.startsWith('#')) return std::nullopt;

    // Split on first colon only
    int colonPos = trimmed.indexOf(':');
    if (colonPos <= 0 || colonPos >= trimmed.length() - 1) return std::nullopt;

    QString user = trimmed.left(colonPos).trimmed();
    QString pass = trimmed.mid(colonPos + 1).trimmed();

    if (user.isEmpty() || pass.isEmpty()) return std::nullopt;

    ComboEntry entry;
    entry.username = user;
    entry.password = pass;
    return entry;
}

bool ComboParser::saveHits(const QString& filePath,
                           const QList<ComboEntry>& valueHits,
                           const QList<ComboEntry>& noValueHits,
                           const QList<ComboEntry>& guardedHits) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

    QTextStream out(&file);
    out << "=== Steam Checker Results ===\n";
    out << "Generated: " << QDateTime::currentDateTime().toString(Qt::ISODate) << "\n\n";

    out << "----- HAS VALUE (" << valueHits.size() << ") -----\n";
    if (valueHits.isEmpty()) {
        out << "(none)\n";
    } else {
        for (int i = 0; i < valueHits.size(); ++i) {
            out << (i + 1) << ". " << valueHits[i].toString() << "\n";
        }
    }

    out << "\n----- NO VALUE (" << noValueHits.size() << ") -----\n";
    if (noValueHits.isEmpty()) {
        out << "(none)\n";
    } else {
        for (int i = 0; i < noValueHits.size(); ++i) {
            out << (i + 1) << ". " << noValueHits[i].toString() << "\n";
        }
    }

    out << "\n----- GUARDED (2FA) (" << guardedHits.size() << ") -----\n";
    if (guardedHits.isEmpty()) {
        out << "(none)\n";
    } else {
        for (int i = 0; i < guardedHits.size(); ++i) {
            out << (i + 1) << ". " << guardedHits[i].toString() << " | 2FA\n";
        }
    }

    return true;
}

bool ComboParser::saveResults(const QString& filePath, const QList<ComboEntry>& combos) {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return false;

    QTextStream out(&file);
    for (const auto& c : combos) {
        out << c.toString() << "\n";
    }
    return true;
}