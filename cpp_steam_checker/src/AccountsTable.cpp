#include "AccountsTable.h"
#include <QHeaderView>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QTextStream>
#include <QDateTime>

AccountsTable::AccountsTable(QWidget* parent) : QTableView(parent) {
    setupModel();
    setupContextMenu();

    // View settings
    setAlternatingRowColors(true);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setSortingEnabled(true);
    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
        m_contextMenu->exec(viewport()->mapToGlobal(pos));
    });

    horizontalHeader()->setStretchLastSection(false);
    horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    horizontalHeader()->setSectionsMovable(true);
    verticalHeader()->setVisible(false);
    verticalHeader()->setDefaultSectionSize(28);

    // Column widths
    setColumnWidth(Col_Status, 100);
    setColumnWidth(Col_Username, 180);
    setColumnWidth(Col_Password, 120);
    setColumnWidth(Col_Persona, 150);
    setColumnWidth(Col_SteamID, 140);
    setColumnWidth(Col_Country, 70);
    setColumnWidth(Col_Level, 60);
    setColumnWidth(Col_Games, 70);
    setColumnWidth(Col_Notable, 80);
    setColumnWidth(Col_VAC, 60);
    setColumnWidth(Col_TradeBan, 80);
    setColumnWidth(Col_Guard, 80);
    setColumnWidth(Col_Wallet, 100);
    setColumnWidth(Col_Time, 70);
    setColumnWidth(Col_Proxy, 120);

    connect(selectionModel(), &QItemSelectionModel::selectionChanged,
            this, [this](const QItemSelection& selected, const QItemSelection&) {
                if (!selected.indexes().isEmpty()) {
                    int row = m_proxyModel->mapToSource(selected.indexes().first()).row();
                    if (row >= 0 && row < m_allResults.size()) {
                        emit accountSelected(m_allResults[row]);
                    }
                }
            });
}

void AccountsTable::setupModel() {
    m_model = new QStandardItemModel(0, Col_Count, this);
    m_model->setHorizontalHeaderLabels({
        "Status", "Username", "Password", "Persona", "SteamID",
        "Country", "Level", "Games", "Notable", "VAC", "Trade Ban",
        "Guard", "Wallet", "Time", "Proxy"
    });

    m_proxyModel = new QSortFilterProxyModel(this);
    m_proxyModel->setSourceModel(m_model);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxyModel->setFilterKeyColumn(-1);  // Search all columns
    setModel(m_proxyModel);
}

void AccountsTable::setupContextMenu() {
    m_contextMenu = new QMenu(this);

    auto* copyAction = m_contextMenu->addAction("Copy username:password");
    connect(copyAction, &QAction::triggered, this, [this]() {
        auto indexes = selectionModel()->selectedRows();
        if (indexes.size() == 1) {
            int row = m_proxyModel->mapToSource(indexes.first()).row();
            if (row >= 0 && row < m_allResults.size()) {
                emit copyAccount(m_allResults[row]);
            }
        }
    });

    auto* copyAllAction = m_contextMenu->addAction("Copy all selected");
    connect(copyAllAction, &QAction::triggered, this, [this]() {
        QStringList lines;
        for (auto idx : selectionModel()->selectedRows()) {
            int row = m_proxyModel->mapToSource(idx).row();
            if (row >= 0 && row < m_allResults.size()) {
                lines << m_allResults[row].username + ":" + m_allResults[row].password;
            }
        }
        QApplication::clipboard()->setText(lines.join("\n"));
    });

    m_contextMenu->addSeparator();

    auto* viewGamesAction = m_contextMenu->addAction("View Game Library");
    connect(viewGamesAction, &QAction::triggered, this, [this]() {
        auto indexes = selectionModel()->selectedRows();
        if (indexes.size() == 1) {
            int row = m_proxyModel->mapToSource(indexes.first()).row();
            if (row >= 0 && row < m_allResults.size() && !m_allResults[row].steamId.isEmpty()) {
                emit requestGameLibrary(m_allResults[row].steamId);
            }
        }
    });

    m_contextMenu->addSeparator();

    auto* exportAction = m_contextMenu->addAction("Export Selected...");
    connect(exportAction, &QAction::triggered, this, &AccountsTable::exportSelected);
}

void AccountsTable::addResult(const AccountResult& result) {
    m_allResults.append(result);

    int row = m_model->rowCount();
    m_model->insertRow(row);

    auto setItem = [this, row](int col, const QString& text, const QColor& color = QColor(),
                                Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter) {
        auto* item = new QStandardItem(text);
        item->setTextAlignment(align);
        if (color.isValid()) item->setForeground(color);
        item->setEditable(false);
        m_model->setItem(row, col, item);
    };

    QColor statusColor = this->statusColor(result.status);
    setItem(Col_Status, result.statusString(), statusColor, Qt::AlignCenter);
    setItem(Col_Username, result.username);
    setItem(Col_Password, result.password);
    setItem(Col_Persona, result.personaName.isEmpty() ? "—" : result.personaName);
    setItem(Col_SteamID, result.steamId.isEmpty() ? "—" : result.steamId);
    setItem(Col_Country, result.country.isEmpty() ? "—" : result.country, QColor(), Qt::AlignCenter);
    setItem(Col_Level, result.steamLevel > 0 ? QString::number(result.steamLevel) : "—", QColor(), Qt::AlignCenter);
    setItem(Col_Games, result.gameCount > 0 ? QString::number(result.gameCount) : "—", QColor(), Qt::AlignCenter);
    setItem(Col_Notable, result.notableGames.isEmpty() ? "—" : QString::number(result.notableGames.size()),
            result.notableGames.isEmpty() ? QColor() : QColor("#FFAA00"), Qt::AlignCenter);
    setItem(Col_VAC, result.vacBans > 0 ? QString::number(result.vacBans) : "0",
            result.vacBans > 0 ? QColor("#FF4444") : QColor("#20C060"), Qt::AlignCenter);
    setItem(Col_TradeBan, result.tradeBanState.isEmpty() ? "—" : result.tradeBanState,
            result.tradeBanState == "banned" ? QColor("#FF4444") : QColor(), Qt::AlignCenter);
    setItem(Col_Guard, result.guardType, result.guardType != "None" ? QColor("#00AAFF") : QColor(), Qt::AlignCenter);
    setItem(Col_Wallet, result.walletBalance.isEmpty() ? "N/A" : result.walletBalance, QColor(), Qt::AlignRight | Qt::AlignVCenter);
    setItem(Col_Time, QString::number(result.elapsedMs / 1000.0, 'f', 1) + "s", QColor(), Qt::AlignCenter);
    setItem(Col_Proxy, result.proxyUsed.isEmpty() ? "Direct" : result.proxyUsed);
}

void AccountsTable::clearResults() {
    m_model->removeRows(0, m_model->rowCount());
    m_allResults.clear();
}

void AccountsTable::setFilter(const QString& filterText, AccountResult::Status filterStatus) {
    m_currentFilter = filterText;
    m_currentStatusFilter = filterStatus;

    m_proxyModel->setFilterFixedString(filterText);
    // For status filter, we'd need a custom filter - for now just text search
}

QList<AccountResult> AccountsTable::getAllResults() const {
    return m_allResults;
}

QList<AccountResult> AccountsTable::getFilteredResults() const {
    QList<AccountResult> filtered;
    for (int i = 0; i < m_proxyModel->rowCount(); ++i) {
        int sourceRow = m_proxyModel->mapToSource(m_proxyModel->index(i, 0)).row();
        if (sourceRow >= 0 && sourceRow < m_allResults.size()) {
            filtered.append(m_allResults[sourceRow]);
        }
    }
    return filtered;
}

QString AccountsTable::statusToString(AccountResult::Status s) const {
    switch (s) {
        case AccountResult::Status::Hit: return "HIT";
        case AccountResult::Status::Bad: return "BAD";
        case AccountResult::Status::Error: return "ERROR";
        case AccountResult::Status::Guarded: return "GUARDED";
        case AccountResult::Status::Checking: return "CHECKING";
        default: return "UNKNOWN";
    }
}

QColor AccountsTable::statusColor(AccountResult::Status s) const {
    switch (s) {
        case AccountResult::Status::Hit: return QColor("#20C060");
        case AccountResult::Status::Bad: return QColor("#FF4444");
        case AccountResult::Status::Error: return QColor("#FF8800");
        case AccountResult::Status::Guarded: return QColor("#00AAFF");
        case AccountResult::Status::Checking: return QColor("#8888FF");
        default: return QColor("#888888");
    }
}