#ifndef RESULTPAGE_H
#define RESULTPAGE_H

#include "SessionReport.h"

#include <QWidget>

class QLabel;
class QPushButton;
class QStackedWidget;
class AppUsageBars;
class ProgressRing;
class SessionTimeline;
class SummaryCard;
class Workflow;

// Session report: focus ratio, key numbers, timeline and per-app usage.
class ResultPage : public QWidget
{
    Q_OBJECT

public:
    explicit ResultPage(QWidget *parent = nullptr);

    void showReport(const Workflow &session, const SessionReport &report);
    /// Replaces the report with an explanation (no data, analysis failed...).
    void showMessage(const QString &message);
    void setWorkflowName(const QString &name);

signals:
    void backRequested();

private:
    void setupUI();
    void saveImage();

    QLabel *workflowNameLabel{};
    QLabel *metaLabel{};
    QStackedWidget *bodyStack{};
    QWidget *reportBody{};
    QLabel *emptyText{};

    ProgressRing *focusRing{};
    SummaryCard *focusCard{};
    SummaryCard *offTaskCard{};
    SummaryCard *distractionCard{};
    SummaryCard *longestFocusCard{};
    SessionTimeline *timeline{};
    AppUsageBars *appBars{};
    QLabel *appsLabel{};
    QLabel *logPathLabel{};
    QPushButton *saveBtn{};
    QString imageStamp;
};

#endif // RESULTPAGE_H
