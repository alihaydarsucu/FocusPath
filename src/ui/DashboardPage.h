#pragma once

#include <QWidget>
#include <QVector>
#include <memory>
#include "Workflow.h"

class SummaryCard;
class WeeklyBarChart;
class QLabel;
class QVBoxLayout;

class DashboardPage : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardPage(QWidget *parent = nullptr);

signals:
    void pageRequested(int index);
    void startWorkflowRequested(Workflow &workflow);
    void reportRequested(const Workflow &workflow);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void loadWorkflows();
    void refreshStats();
    void buildRecentSessions();
    void clearLayout(QLayout *layout);

    QVector<Workflow> workflows;   // finished sessions, newest first
    int templateCount = 0;

    QLabel *greetingLabel{};
    QLabel *todayLabel{};
    SummaryCard *sessionsCard{};
    SummaryCard *longestCard{};
    SummaryCard *templatesCard{};
    QLabel *weekFocusBig{};
    QLabel *weekFocusCaption{};
    WeeklyBarChart *chart{};
    QVBoxLayout *recentLayout{};

    std::unique_ptr<Workflow> activeWorkflow;
};
