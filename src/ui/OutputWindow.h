#pragma once

#include "FocusSource.h"
#include "ResultPage.h"
#include "Workflow.h"
#include "WorkflowPage.h"

#include <QStackedWidget>
#include <QString>
#include <QVector>
#include <QWidget>

#include <functional>
#include <memory>

// Hosts the running-session page and the session report.
class OutputWindow : public QWidget {
    Q_OBJECT
public:
    explicit OutputWindow(QWidget *parent = nullptr);

    void setFocusProvider(std::function<FocusInfo()> provider);

public slots:
    /// Shows the countdown for a session that MainWindow just started.
    void startSession(const Workflow &session);
    /// Shows the report of a finished (or past) session.
    void showReportForWorkflow(const Workflow &workflow);
    /// Shows one combined report for all work blocks of a Pomodoro run.
    void showPomodoroSummary(const QVector<Workflow> &blocks);

signals:
    void sessionFinished(qint64 elapsedSeconds, bool completed);
    /// Pomodoro: a work block finished; its log/tracking can be closed.
    void workBlockCompleted(qint64 elapsedSeconds);
    /// Pomodoro: the next work block is about to start.
    void nextBlockRequested();
    void backToDashboardRequested();
    void sectionChanged(const QString &title, const QString &subtitle);

private:
    QString logFileFor(const Workflow &wf) const;
    QString findLogByTimestamp(const Workflow &wf) const;
    void loadResults();

    std::unique_ptr<Workflow> workflow; // owned copy; never points into a caller's stack
    WorkflowPage *workflowPage{};
    QWidget *workflowScroll{};
    ResultPage *resultPage{};
    QStackedWidget *stacked{};
};
