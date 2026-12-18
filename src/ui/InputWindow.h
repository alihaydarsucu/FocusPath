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
    bool isDashboardShown() const { return stack->currentIndex() == 0; }

public slots:
    void showDashboard();
    /// Shows a section by sidebar index (0 dashboard, 1 setup, 2 history, 3 templates).
    void showPage(int index);
    /// Hosts the session/report screens next to the sidebar.
    void addOutputPage(QWidget *page);
    void showOutputPage();
    /// While a session runs the sidebar is locked so the timer stays visible.
    void setNavigationLocked(bool locked);

signals:
    void requestOutputPage(Workflow &workflow);
    void reportRequested(const Workflow &workflow);

    /// Emitted whenever the active section changes so the shell can update the
    /// header bar (title + subtitle).
    void sectionChanged(const QString &title, const QString &subtitle);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    /// Opens the template form; a null template starts a new one.
    void openTemplateEditor(const Workflow *existing);

    Sidebar *sidebar;
    QStackedWidget *stack;
    QWidget *outputPage = nullptr;
};
