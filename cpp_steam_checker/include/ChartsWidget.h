#pragma once

#include <QWidget>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QLineSeries>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QValueAxis>
#include <QtCharts/QCategoryAxis>
#include <QTimer>
#include "DataModels.h"

class ChartsWidget : public QWidget {
    Q_OBJECT
public:
    explicit ChartsWidget(QWidget* parent = nullptr);

    void updateStats(const CheckerStats& stats);
    void addDataPoint(const CheckerStats& stats);
    void clear();

private:
    void setupUI();
    void setupPieChart();
    void setupRateChart();
    void setupCountryChart();

    QtCharts::QChartView* m_pieChartView = nullptr;
    QtCharts::QChartView* m_rateChartView = nullptr;
    QtCharts::QChartView* m_countryChartView = nullptr;

    QtCharts::QPieSeries* m_pieSeries = nullptr;
    QtCharts::QLineSeries* m_cpmSeries = nullptr;
    QtCharts::QLineSeries* m_checkedSeries = nullptr;
    QtCharts::QBarSeries* m_countrySeries = nullptr;
    QMap<QString, QtCharts::QBarSet*> m_countrySets;

    QTimer* m_updateTimer = nullptr;
    QList<QPointF> m_cpmHistory;
    QList<QPointF> m_checkedHistory;
    qint64 m_startTime = 0;
};
