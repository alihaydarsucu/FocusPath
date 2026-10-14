#pragma once
#include <QWidget>
#include <QString>
#include "Workflow.h"
#include <QStackedWidget>

// Forward declarations
class DashboardPage;
class WorkflowSetupPage;
class HistoryPage;
class Sidebar;

class InputWindow : public QWidget
{
    Q_OBJECT

public:
    explicit InputWindow(QWidget *parent = nullptr);

public slots:
    void showDashboard();

signals:
    void requestOutputPage(Workflow &workflow);
    void startRequested();
    void reportRequested(const Workflow &workflow);

    /// Emitted whenever the active section changes so the shell can update the
    /// header bar (title + subtitle).
    void sectionChanged(const QString &title, const QString &subtitle);

private:
    Sidebar *sidebar;
    QStackedWidget *stack;
};
