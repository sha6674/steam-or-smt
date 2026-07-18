#include "AccountDetailWidget.h"
#include <QScrollArea>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QPixmap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>

AccountDetailWidget::AccountDetailWidget(QWidget* parent) : QWidget(parent) {
    setupUI();
}

void AccountDetailWidget::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Scroll area
    auto* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* content = new QWidget();
    content->setStyleSheet("background: transparent;");
    auto* layout = new QVBoxLayout(content);
    layout->setSpacing(16);
    layout->setContentsMargins(16, 16, 16, 16);

    // Header with avatar and basic info
    auto* headerFrame = new QFrame();
    headerFrame->setObjectName("statCard");
    auto* headerLayout = new QHBoxLayout(headerFrame);
    headerLayout->setContentsMargins(20, 16, 20, 16);

    m_avatarLabel = new QLabel();
    m_avatarLabel->setFixedSize(64, 64);
    m_avatarLabel->setStyleSheet("background: #2A2A4A; border-radius: 32px; border: 2px solid #3A3A5A;");
    m_avatarLabel->setAlignment(Qt::AlignCenter);
    m_avatarLabel->setText("👤");
    m_avatarLabel->setFont(QFont("", 24));
    headerLayout->addWidget(m_avatarLabel);

    auto* infoLayout = new QVBoxLayout();
    infoLayout->setSpacing(4);

    m_usernameLabel = new QLabel("No account selected");
    m_usernameLabel->setStyleSheet("font-size: 18px; font-weight: 700; color: #E0E0E0;");
    infoLayout->addWidget(m_usernameLabel);

    m_statusLabel = new QLabel("—");
    m_statusLabel->setStyleSheet("font-size: 13px; color: #8A8AAF;");
    infoLayout->addWidget(m_statusLabel);

    headerLayout->addLayout(infoLayout);
    headerLayout->addStretch();

    layout->addWidget(headerFrame);

    // Details grid
    auto* detailsFrame = new QFrame();
    detailsFrame->setObjectName("statCard");
    auto* detailsLayout = new QGridLayout(detailsFrame);
    detailsLayout->setSpacing(12);
    detailsLayout->setContentsMargins(20, 16, 20, 16);

    // Row 0
    createInfoRow("Persona Name:", "", detailsLayout, 0, 0, &m_personaLabel);
    createInfoRow("Steam ID:", "", detailsLayout, 0, 2, &m_steamIdLabel);

    // Row 1
    createInfoRow("Country:", "", detailsLayout, 1, 0, &m_countryLabel);
    createInfoRow("Steam Level:", "", detailsLayout, 1, 2, &m_levelLabel);

    // Row 2
    createInfoRow("Games Owned:", "", detailsLayout, 2, 0, &m_gamesLabel);
    createInfoRow("Notable Games:", "", detailsLayout, 2, 2, &m_notableLabel);

    // Row 3
    createInfoRow("VAC Bans:", "", detailsLayout, 3, 0, &m_vacLabel);
    createInfoRow("Trade Ban:", "", detailsLayout, 3, 2, &m_tradeBanLabel);

    // Row 4
    createInfoRow("Steam Guard:", "", detailsLayout, 4, 0, &m_guardLabel);
    createInfoRow("Wallet Balance:", "", detailsLayout, 4, 2, &m_walletLabel);

    // Row 5
    createInfoRow("Limited Account:", "", detailsLayout, 5, 0, &m_limitedLabel);
    createInfoRow("Checked:", "", detailsLayout, 5, 2, &m_checkTimeLabel);

    // Row 6
    createInfoRow("Proxy Used:", "", detailsLayout, 6, 0, &m_proxyLabel);
    createInfoRow("Check Time:", "", detailsLayout, 6, 2, &m_elapsedLabel);

    layout->addWidget(detailsFrame);
    layout->addStretch();

    scroll->setWidget(content);
    mainLayout->addWidget(scroll);
}

void AccountDetailWidget::createInfoRow(const QString& label, const QString& value,
                                         QGridLayout* layout, int row, int col,
                                         QLabel** valueLabelPtr) {
    auto* labelWidget = new QLabel(label);
    labelWidget->setStyleSheet("font-weight: 600; color: #B0B0D0; font-size: 12px;");
    layout->addWidget(labelWidget, row, col);

    auto* valueLabel = new QLabel(value);
    valueLabel->setStyleSheet("color: #E0E0E0; font-size: 13px;");
    valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    valueLabel->setWordWrap(true);
    layout->addWidget(valueLabel, row, col + 1);
    layout->setColumnStretch(col + 1, 1);

    if (valueLabelPtr) *valueLabelPtr = valueLabel;
}

void AccountDetailWidget::setAccount(const AccountResult& result) {
    m_usernameLabel->setText(QString("%1:%2").arg(result.username, result.password));
    m_statusLabel->setText(result.statusString());
    m_statusLabel->setStyleSheet(QString("font-size: 13px; font-weight: 600; color: %1;").arg(result.statusColor()));

    m_personaLabel->setText(result.personaName.isEmpty() ? "—" : result.personaName);
    m_steamIdLabel->setText(result.steamId.isEmpty() ? "—" : result.steamId);
    m_countryLabel->setText(result.country.isEmpty() ? "—" : result.country);
    m_levelLabel->setText(result.steamLevel > 0 ? QString::number(result.steamLevel) : "—");
    m_gamesLabel->setText(result.gameCount > 0 ? QString::number(result.gameCount) : "—");
    m_notableLabel->setText(result.notableGames.isEmpty() ? "0" : QString::number(result.notableGames.size()));

    QString vacText = result.vacBans > 0
        ? QString("%1 ⚠").arg(result.vacBans)
        : "0 ✓";
    m_vacLabel->setText(vacText);
    m_vacLabel->setStyleSheet(result.vacBans > 0
        ? "color: #FF4444; font-weight: 600; font-size: 13px;"
        : "color: #20C060; font-size: 13px;");

    m_tradeBanLabel->setText(result.tradeBanState.isEmpty() ? "—" : result.tradeBanState);
    if (result.tradeBanState == "banned") {
        m_tradeBanLabel->setStyleSheet("color: #FF4444; font-weight: 600;");
    }

    m_guardLabel->setText(result.guardType);
    if (result.guardType != "None") {
        m_guardLabel->setStyleSheet("color: #00AAFF; font-weight: 600;");
    }

    m_walletLabel->setText(result.walletBalance.isEmpty() ? "N/A" : result.walletBalance);
    m_limitedLabel->setText(result.limited ? "Yes ⚠" : "No ✓");
    m_limitedLabel->setStyleSheet(result.limited
        ? "color: #FFAA00; font-weight: 600;"
        : "color: #20C060;");

    m_checkTimeLabel->setText(result.checkTime.isValid()
        ? result.checkTime.toString("yyyy-MM-dd HH:mm:ss")
        : "—");

    m_proxyLabel->setText(result.proxyUsed.isEmpty() ? "Direct" : result.proxyUsed);
    m_elapsedLabel->setText(QString("%1s").arg(result.elapsedMs / 1000.0, 0, 'f', 1));
}

void AccountDetailWidget::clear() {
    m_usernameLabel->setText("No account selected");
    m_statusLabel->setText("—");
    m_statusLabel->setStyleSheet("font-size: 13px; color: #8A8AAF;");

    QList<QLabel*> labels = { m_personaLabel, m_steamIdLabel, m_countryLabel, m_levelLabel,
                              m_gamesLabel, m_notableLabel, m_vacLabel, m_tradeBanLabel,
                              m_guardLabel, m_walletLabel, m_limitedLabel, m_checkTimeLabel,
                              m_proxyLabel, m_elapsedLabel };
    for (auto* l : labels) l->setText("—");
    m_vacLabel->setStyleSheet("color: #20C060; font-size: 13px;");
    m_limitedLabel->setStyleSheet("color: #20C060;");
    m_guardLabel->setStyleSheet("color: #E0E0E0; font-size: 13px;");
}