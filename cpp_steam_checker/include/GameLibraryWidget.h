#pragma once

#include <QWidget>
#include <QTableView>
#include <QStandardItemModel>
#include <QLabel>
#include "DataModels.h"

class GameLibraryWidget : public QWidget {
    Q_OBJECT
public:
    explicit GameLibraryWidget(QWidget* parent = nullptr);

    void setGames(const QList<GameInfo>& games, const QString& accountName = "");
    void clear();

signals:
    void gameSelected(const GameInfo& game);

private:
    void setupUI();
    QString formatPlaytime(int minutes) const;

    QTableView* m_table = nullptr;
    QStandardItemModel* m_model = nullptr;
    QLabel* m_summaryLabel = nullptr;
    QLabel* m_accountLabel = nullptr;
};
