#include "GameLibraryWidget.h"
#include <QVBoxLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QSortFilterProxyModel>

GameLibraryWidget::GameLibraryWidget(QWidget* parent) : QWidget(parent) {
    setupUI();
}

void GameLibraryWidget::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(8);
    layout->setContentsMargins(0, 0, 0, 0);

    // Header
    auto* headerLayout = new QHBoxLayout();
    m_accountLabel = new QLabel("Game Library");
    m_accountLabel->setStyleSheet("font-size: 16px; font-weight: 600; color: #E0E0E0;");
    headerLayout->addWidget(m_accountLabel);
    headerLayout->addStretch();
    m_summaryLabel = new QLabel("No account selected");
    m_summaryLabel->setStyleSheet("color: #8A8AAF; font-size: 12px;");
    headerLayout->addWidget(m_summaryLabel);
    layout->addLayout(headerLayout);

    // Table
    m_model = new QStandardItemModel(0, 5, this);
    m_model->setHorizontalHeaderLabels({"#", "Game Name", "App ID", "Playtime", "Notable"});

    auto* proxyModel = new QSortFilterProxyModel(this);
    proxyModel->setSourceModel(m_model);
    proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    proxyModel->setFilterKeyColumn(1);  // Filter by game name

    m_table = new QTableView();
    m_table->setModel(proxyModel);
    m_table->setAlternatingRowColors(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setSortingEnabled(true);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(26);

    m_table->setColumnWidth(0, 50);
    m_table->setColumnWidth(2, 80);
    m_table->setColumnWidth(3, 100);
    m_table->setColumnWidth(4, 70);

    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, [this, proxyModel](const QItemSelection& selected, const QItemSelection&) {
                if (!selected.indexes().isEmpty()) {
                    int row = proxyModel->mapToSource(selected.indexes().first()).row();
                    if (row >= 0 && row < m_model->rowCount()) {
                        GameInfo game;
                        game.appId = m_model->item(row, 2)->text().toUInt();
                        game.name = m_model->item(row, 1)->text();
                        game.playtimeMinutes = m_model->item(row, 3)->data(Qt::UserRole).toInt();
                        game.isNotable = m_model->item(row, 4)->text() == "⭐";
                        emit gameSelected(game);
                    }
                }
            });

    layout->addWidget(m_table);
}

void GameLibraryWidget::setGames(const QList<GameInfo>& games, const QString& accountName) {
    m_model->removeRows(0, m_model->rowCount());

    if (!accountName.isEmpty()) {
        m_accountLabel->setText(QString("Game Library — %1").arg(accountName));
    }

    int totalPlaytime = 0;
    int playedCount = 0;
    for (const auto& g : games) {
        totalPlaytime += g.playtimeMinutes;
        if (g.playtimeMinutes > 0) playedCount++;
    }

    int hours = totalPlaytime / 60;
    int mins = totalPlaytime % 60;
    m_summaryLabel->setText(QString("%1 games total • %2 played • %3h %4m total playtime")
                                .arg(games.size()).arg(playedCount).arg(hours).arg(mins));

    for (int i = 0; i < games.size(); ++i) {
        const auto& g = games[i];
        int row = m_model->rowCount();
        m_model->insertRow(row);

        auto setItem = [this, row](int col, const QString& text,
                                    Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter,
                                    const QVariant& userData = QVariant()) {
            auto* item = new QStandardItem(text);
            item->setTextAlignment(align);
            item->setEditable(false);
            if (userData.isValid()) item->setData(userData, Qt::UserRole);
            m_model->setItem(row, col, item);
        };

        setItem(0, QString::number(i + 1), Qt::AlignCenter);
        setItem(1, g.name);
        setItem(2, QString::number(g.appId), Qt::AlignCenter);
        setItem(3, formatPlaytime(g.playtimeMinutes), Qt::AlignRight | Qt::AlignVCenter, g.playtimeMinutes);
        setItem(4, g.isNotable ? "⭐" : "", Qt::AlignCenter);

        if (g.isNotable) {
            for (int c = 0; c < 5; ++c) {
                if (auto* item = m_model->item(row, c)) {
                    item->setForeground(QColor("#FFAA00"));
                    item->setFont(QFont("", -1, QFont::Bold));
                }
            }
        }
    }
}

void GameLibraryWidget::clear() {
    m_model->removeRows(0, m_model->rowCount());
    m_accountLabel->setText("Game Library");
    m_summaryLabel->setText("No account selected");
}

QString GameLibraryWidget::formatPlaytime(int minutes) const {
    if (minutes == 0) return "Never played";
    if (minutes < 60) return QString("%1m").arg(minutes);
    int hours = minutes / 60;
    int mins = minutes % 60;
    if (hours >= 1000) return QString("%1h").arg(hours);
    return QString("%1h %2m").arg(hours).arg(mins);
}