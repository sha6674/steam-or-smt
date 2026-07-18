#pragma once

#include <QTableView>
#include <QStandardItemModel>
#include <QSortFilterProxyModel>
#include <QMenu>
#include "DataModels.h"

class AccountsTable : public QTableView {
    Q_OBJECT
public:
    explicit AccountsTable(QWidget* parent = nullptr);

    void addResult(const AccountResult& result);
    void clearResults();
    void setFilter(const QString& filterText, AccountResult::Status filterStatus = AccountResult::Status::Unknown);
    QList<AccountResult> getAllResults() const;
    QList<AccountResult> getFilteredResults() const;

signals:
    void accountSelected(const AccountResult& result);
    void requestGameLibrary(const QString& steamId);
    void copyAccount(const AccountResult& result);
    void exportSelected();

private:
    void setupModel();
    void setupContextMenu();
    QString statusToString(AccountResult::Status s) const;
    QColor statusColor(AccountResult::Status s) const;

    QStandardItemModel* m_model = nullptr;
    QSortFilterProxyModel* m_proxyModel = nullptr;
    QMenu* m_contextMenu = nullptr;
    QList<AccountResult> m_allResults;
    QString m_currentFilter;
    AccountResult::Status m_currentStatusFilter = AccountResult::Status::Unknown;

    enum Columns {
        Col_Status = 0,
        Col_Username,
        Col_Password,
        Col_Persona,
        Col_SteamID,
        Col_Country,
        Col_Level,
        Col_Games,
        Col_Notable,
        Col_VAC,
        Col_TradeBan,
        Col_Guard,
        Col_Wallet,
        Col_Time,
        Col_Proxy,
        Col_Count
    };
};
