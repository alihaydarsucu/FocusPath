#ifndef RESULTPAGE_H
#define RESULTPAGE_H

#include <QWidget>
#include <QLabel>
#include <vector>
#include <string>

#include "AppUsageAnalyzer.hpp"
#include "AttentionAnalyzer.hpp"
#include "GraphicGeneratorStructs.h"

#include <QSvgWidget>

class SummaryCard;

class ResultPage : public QWidget
{
    Q_OBJECT

public:
    explicit ResultPage(QWidget *parent = nullptr);

    void showResults(const AppUsageAnalyzer::AppUsageResult &usage,
                     const AttentionAnalyzer::AttentionStats &attention,
                     const QString &logFile,
                     const std::vector<std::string> &trackedApps,
                     const SessionCharts &charts);

    void showMessage(const QString &message);
    void setWorkflowName(const QString &name);

signals:
    void backRequested();

private:
    void setupUI();
    static QString formatMs(long long ms);

    // Header
    QLabel *workflowNameLabel{};
    QLabel *statusLabel{};

    // Metric cards
    SummaryCard *focusCard{};
    SummaryCard *unfocusCard{};
    SummaryCard *focusRateCard{};
    SummaryCard *distractionCard{};
    SummaryCard *longestFocusCard{};
    SummaryCard *longestDistractCard{};

    // Session details
    QLabel *appsLabel{};
    QLabel *logPathLabel{};

    // Charts
    QSvgWidget *usageChart{};
    QSvgWidget *timelineChart{};
    QSvgWidget *pieChart{};
    QSvgWidget *statsChart{};
};

#endif // RESULTPAGE_H
