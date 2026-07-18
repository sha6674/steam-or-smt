#pragma once

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include "DataModels.h"

class AccountDetailWidget : public QWidget {
    Q_OBJECT
public:
    explicit AccountDetailWidget(QWidget* parent = nullptr);

    void setAccount(const AccountResult& result);
    void clear();

private:
    void setupUI();
    void createInfoRow(const QString& label, const QString& value, QLayout* layout);
    QString formatPlaytime(int minutes) const;

    QLabel* m_avatarLabel = nullptr;
    QLabel* m_usernameLabel = nullptr;
    QLabel* m_statusLabel = nullptr;
    QLabel* m_personaLabel = nullptr;
    QLabel* m_steamIdLabel = nullptr;
    QLabel* m_countryLabel = nullptr;
    QLabel* m_levelLabel = nullptr;
    QLabel* m_gamesLabel = nullptr;
    QLabel* m_notableLabel = nullptr;
    QLabel* m_vacLabel = nullptr;
    QLabel* m_tradeBanLabel = nullptr;
    QLabel* m_guardLabel = nullptr;
    QLabel* m_walletLabel = nullptr;
    QLabel* m_limitedLabel = nullptr;
    QLabel* m_checkTimeLabel = nullptr;
    QLabel* m_proxyLabel = nullptr;
    QLabel* m_elapsedLabel = nullptr;
};
