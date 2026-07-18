#include "ChartsWidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QtCharts/QPieSlice>
#include <QtCharts/QChart>
#include <QDateTime>
#include <QRandomGenerator>

ChartsWidget::ChartsWidget(QWidget* parent) : QWidget(parent) {
    setupUI();

    m_updateTimer = new QTimer(this);
    m_updateTimer->setInterval(2000);
    connect(m_updateTimer, &QTimer::timeout, this, [this]() {
        // Update animations
        if (m_pieChartView && m_pieChartView->chart()) {
            m_pieChartView->chart()->update();
        }
    });
    m_updateTimer->start();
}

void ChartsWidget::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(16);
    layout->setContentsMargins(0, 0, 0, 0);

    // Title
    auto* title = new QLabel("Analytics");
    title->setStyleSheet("font-size: 24px; font-weight: 700; color: #E0E0E0; margin-bottom: 8px;");
    layout->addWidget(title);

    // Charts grid
    auto* grid = new QGridLayout();
    grid->setSpacing(16);

    // Pie Chart - Account Status Distribution
    auto* pieFrame = new QFrame();
    pieFrame->setObjectName("statCard");
    auto* pieLayout = new QVBoxLayout(pieFrame);
    pieLayout->setContentsMargins(16, 16, 16, 16);

    auto* pieTitle = new QLabel("Account Status");
    pieTitle->setStyleSheet("font-weight: 600; color: #B0B0D0; font-size: 14px;");
    pieLayout->addWidget(pieTitle);

    m_pieChartView = new QtCharts::QChartView();
    m_pieChartView->setRenderHint(QPainter::Antialiasing);
    m_pieChartView->setMinimumHeight(250);
    setupPieChart();
    pieLayout->addWidget(m_pieChartView);

    grid->addWidget(pieFrame, 0, 0);

    // Rate Chart - CPM over time
    auto* rateFrame = new QFrame();
    rateFrame->setObjectName("statCard");
    auto* rateLayout = new QVBoxLayout(rateFrame);
    rateLayout->setContentsMargins(16, 16, 16, 16);

    auto* rateTitle = new QLabel("Check Rate (CPM)");
    rateTitle->setStyleSheet("font-weight: 600; color: #B0B0D0; font-size: 14px;");
    rateLayout->addWidget(rateTitle);

    m_rateChartView = new QtCharts::QChartView();
    m_rateChartView->setRenderHint(QPainter::Antialiasing);
    m_rateChartView->setMinimumHeight(250);
    setupRateChart();
    rateLayout->addWidget(m_rateChartView);

    grid->addWidget(rateFrame, 0, 1);

    // Country Chart - Top countries
    auto* countryFrame = new QFrame();
    countryFrame->setObjectName("statCard");
    auto* countryLayout = new QVBoxLayout(countryFrame);
    countryLayout->setContentsMargins(16, 16, 16, 16);

    auto* countryTitle = new QLabel("Top Countries (Hits)");
    countryTitle->setStyleSheet("font-weight: 600; color: #B0B0D0; font-size: 14px;");
    countryLayout->addWidget(countryTitle);

    m_countryChartView = new QtCharts::QChartView();
    m_countryChartView->setRenderHint(QPainter::Antialiasing);
    m_countryChartView->setMinimumHeight(250);
    setupCountryChart();
    countryLayout->addWidget(m_countryChartView);

    grid->addWidget(countryFrame, 1, 0, 1, 2);

    layout->addLayout(grid);
}

void ChartsWidget::setupPieChart() {
    auto* chart = new QtCharts::QChart();
    chart->setBackgroundVisible(false);
    chart->setTitle("");
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignBottom);
    chart->legend()->setLabelColor(QColor("#B0B0D0"));
    chart->legend()->setFont(QFont("", 10));

    m_pieSeries = new QtCharts::QPieSeries();
    m_pieSeries->setHoleSize(0.4);
    m_pieSeries->setPieSize(0.9);

    // Initial empty slices
    auto* sliceHit = m_pieSeries->append("Hits", 0);
    sliceHit->setColor(QColor("#20C060"));
    sliceHit->setLabelVisible(true);
    sliceHit->setLabelColor(QColor("#E0E0E0"));

    auto* sliceBad = m_pieSeries->append("Bad", 0);
    sliceBad->setColor(QColor("#FF4444"));
    sliceBad->setLabelVisible(true);
    sliceBad->setLabelColor(QColor("#E0E0E0"));

    auto* sliceGuard = m_pieSeries->append("Guarded", 0);
    sliceGuard->setColor(QColor("#00AAFF"));
    sliceGuard->setLabelVisible(true);
    sliceGuard->setLabelColor(QColor("#E0E0E0"));

    auto* sliceError = m_pieSeries->append("Errors", 0);
    sliceError->setColor(QColor("#FF8800"));
    sliceError->setLabelVisible(true);
    sliceError->setLabelColor(QColor("#E0E0E0"));

    auto* sliceRemaining = m_pieSeries->append("Remaining", 1);
    sliceRemaining->setColor(QColor("#2A2A4A"));
    sliceRemaining->setLabelVisible(false);

    chart->addSeries(m_pieSeries);
    m_pieChartView->setChart(chart);
}

void ChartsWidget::setupRateChart() {
    auto* chart = new QtCharts::QChart();
    chart->setBackgroundVisible(false);
    chart->setTitle("");
    chart->legend()->setVisible(true);
    chart->legend()->setAlignment(Qt::AlignTop);
    chart->legend()->setLabelColor(QColor("#B0B0D0"));

    m_cpmSeries = new QtCharts::QLineSeries();
    m_cpmSeries->setName("CPM");
    m_cpmSeries->setColor(QColor("#1B6EFF"));
    m_cpmSeries->setPen(QPen(QColor("#1B6EFF"), 2));

    m_checkedSeries = new QtCharts::QLineSeries();
    m_checkedSeries->setName("Checked");
    m_checkedSeries->setColor(QColor("#20C060"));
    m_checkedSeries->setPen(QPen(QColor("#20C060"), 2));

    chart->addSeries(m_cpmSeries);
    chart->addSeries(m_checkedSeries);

    auto* axisX = new QtCharts::QValueAxis();
    axisX->setRange(0, 60);
    axisX->setLabelFormat("%d");
    axisX->setTitleText("Time (s)");
    axisX->setLabelsColor(QColor("#8A8AAF"));
    axisX->setGridLineColor(QColor("#2A2A4A"));
    chart->addAxis(axisX, Qt::AlignBottom);
    m_cpmSeries->attachAxis(axisX);
    m_checkedSeries->attachAxis(axisX);

    auto* axisY = new QtCharts::QValueAxis();
    axisY->setRange(0, 100);
    axisY->setTitleText("Rate");
    axisY->setLabelsColor(QColor("#8A8AAF"));
    axisY->setGridLineColor(QColor("#2A2A4A"));
    chart->addAxis(axisY, Qt::AlignLeft);
    m_cpmSeries->attachAxis(axisY);

    auto* axisY2 = new QtCharts::QValueAxis();
    axisY2->setRange(0, 1000);
    axisY2->setLabelsVisible(false);
    chart->addAxis(axisY2, Qt::AlignRight);
    m_checkedSeries->attachAxis(axisY2);

    m_rateChartView->setChart(chart);
}

void ChartsWidget::setupCountryChart() {
    auto* chart = new QtCharts::QChart();
    chart->setBackgroundVisible(false);
    chart->setTitle("");
    chart->legend()->setVisible(false);
    chart->setAnimationOptions(QtCharts::QChart::SeriesAnimations);

    m_countrySeries = new QtCharts::QBarSeries();
    chart->addSeries(m_countrySeries);

    auto* axisX = new QtCharts::QCategoryAxis();
    axisX->setLabelsColor(QColor("#8A8AAF"));
    axisX->setGridLineColor(QColor("#2A2A4A"));
    chart->addAxis(axisX, Qt::AlignBottom);
    m_countrySeries->attachAxis(axisX);

    auto* axisY = new QtCharts::QValueAxis();
    axisY->setRange(0, 10);
    axisY->setLabelsColor(QColor("#8A8AAF"));
    axisY->setGridLineColor(QColor("#2A2A4A"));
    chart->addAxis(axisY, Qt::AlignLeft);
    m_countrySeries->attachAxis(axisY);

    m_countryChartView->setChart(chart);
}

void ChartsWidget::updateStats(const CheckerStats& stats) {
    if (m_startTime == 0 && stats.checked > 0) {
        m_startTime = QDateTime::currentMSecsSinceEpoch();
    }

    // Update pie chart
    if (m_pieSeries) {
        qint64 total = stats.total > 0 ? stats.total : 1;
        qint64 remaining = qMax<int64_t>(0, total - stats.checked);

        // Update slice values
        auto slices = m_pieSeries->slices();
        if (slices.size() >= 5) {
            slices[0]->setValue(stats.hits);
            slices[1]->setValue(stats.bad);
            slices[2]->setValue(stats.guarded);
            slices[3]->setValue(stats.errors);
            slices[4]->setValue(remaining);
        }
    }
}

void ChartsWidget::addDataPoint(const CheckerStats& stats) {
    if (m_startTime == 0) m_startTime = QDateTime::currentMSecsSinceEpoch();

    double elapsedSec = (QDateTime::currentMSecsSinceEpoch() - m_startTime) / 1000.0;

    // Keep last 60 seconds of data
    m_cpmHistory.append({elapsedSec, stats.cpm});
    m_checkedHistory.append({elapsedSec, static_cast<double>(stats.checked)});

    while (!m_cpmHistory.isEmpty() && m_cpmHistory.first().x() < elapsedSec - 60) {
        m_cpmHistory.removeFirst();
        m_checkedHistory.removeFirst();
    }

    // Update series
    m_cpmSeries->clear();
    m_checkedSeries->clear();
    for (const auto& p : m_cpmHistory) m_cpmSeries->append(p);
    for (const auto& p : m_checkedHistory) m_checkedSeries->append(p);

    // Adjust axes
    if (auto* chart = m_rateChartView->chart()) {
        auto axesX = chart->axes(Qt::Horizontal);
        if (!axesX.isEmpty()) {
            axesX.first()->setRange(qMax(0.0, elapsedSec - 60), elapsedSec + 5);
        }
        auto axesY = chart->axes(Qt::Vertical);
        if (axesY.size() >= 2) {
            double maxCpm = 10;
            for (const auto& p : m_cpmHistory) maxCpm = qMax(maxCpm, p.y());
            axesY[0]->setRange(0, qMax(10.0, maxCpm * 1.2));
        }
    }
}

void ChartsWidget::clear() {
    m_cpmHistory.clear();
    m_checkedHistory.clear();
    m_startTime = 0;
    m_cpmSeries->clear();
    m_checkedSeries->clear();
    m_countrySeries->clear();
    m_countrySets.clear();

    if (m_pieSeries) {
        auto slices = m_pieSeries->slices();
        if (slices.size() >= 5) {
            slices[0]->setValue(0);
            slices[1]->setValue(0);
            slices[2]->setValue(0);
            slices[3]->setValue(0);
            slices[4]->setValue(1);
        }
    }
}