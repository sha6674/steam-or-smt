#pragma once

#include <QObject>
#include <QList>
#include "DataModels.h"

class ComboParser : public QObject {
    Q_OBJECT
public:
    explicit ComboParser(QObject* parent = nullptr);

    static QList<ComboEntry> parseFile(const QString& filePath);
    static QList<ComboEntry> parseText(const QString& text);
    static std::optional<ComboEntry> parseLine(const QString& line);

    // Save results to file
    static bool saveHits(const QString& filePath,
                         const QList<ComboEntry>& valueHits,
                         const QList<ComboEntry>& noValueHits,
                         const QList<ComboEntry>& guardedHits);
    static bool saveResults(const QString& filePath, const QList<ComboEntry>& combos);

signals:
    void progress(int current, int total, const QString& message);
    void finished(int totalParsed, int validCount);
};
