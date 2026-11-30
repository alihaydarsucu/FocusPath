#include "InputWindow.h"

#include "Sidebar.h"
#include "DashboardPage.h"
#include "WorkflowSetupPage.h"
#include "HistoryPage.h"
#include "TemplatesPage.h"

#include <QDebug>
#include <QHBoxLayout>
#include <QStackedWidget>

namespace {
const char *kSectionTitles[] = {
    "Dashboard", "Workflow Setup", "History", "Templates"
};
const char *kSectionSubtitles[] = {
    "Your focus at a glance",
    "Build and start a focus session",
    "Past sessions and weekly trends",
    "Saved workflows",
};
} // namespace

InputWindow::InputWindow(QWidget *parent) : QWidget(parent)
{
    qDebug() << "[InputWindow] Initializing";

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    sidebar = new Sidebar(this);

    stack = new QStackedWidget(this);
    stack->setObjectName("ContentArea");

    auto *dashboardPage  = new DashboardPage(this);
    auto *workflowPage   = new WorkflowSetupPage(this);
    auto *historyPage    = new HistoryPage(this);
    auto *templatesPage  = new TemplatesPage(this);

    stack->addWidget(dashboardPage);
    stack->addWidget(workflowPage);
    stack->addWidget(historyPage);
    stack->addWidget(templatesPage);
    stack->setCurrentIndex(0);

    layout->addWidget(sidebar);
    layout->addWidget(stack, 1);

    // Navigation ---------------------------------------------------------
    connect(sidebar, &Sidebar::pageRequested, this, [=](int index) {
        qDebug() << "[InputWindow] Sidebar requested page" << index;
        stack->setCurrentIndex(index);
        emit sectionChanged(kSectionTitles[index], kSectionSubtitles[index]);
    });

    connect(workflowPage, &WorkflowSetupPage::startWorkflow,
            this, [=](Workflow &workflow) {
                emit requestOutputPage(workflow);
            });

    connect(templatesPage, &TemplatesPage::startWorkflow,
            this, [=](Workflow &workflow) {
                emit requestOutputPage(workflow);
            });

    connect(historyPage, &HistoryPage::startWorkflow,
            this, [=](Workflow &workflow) {
                emit requestOutputPage(workflow);
            });

    connect(historyPage, &HistoryPage::viewReportRequested,
            this, [=](const Workflow &workflow) {
                emit reportRequested(workflow);
            });

    connect(workflowPage, &WorkflowSetupPage::backToDashboard, this, [=]() {
        stack->setCurrentIndex(0);
        sidebar->setCurrentIndex(0);
        emit sectionChanged(kSectionTitles[0], kSectionSubtitles[0]);
    });

    connect(dashboardPage, &DashboardPage::pageRequested,
            this, [=](int index) {
                qDebug() << "[InputWindow] Dashboard requested page" << index;
                stack->setCurrentIndex(index);
                sidebar->setCurrentIndex(index);
                if (index >= 0 && index < 4)
                    emit sectionChanged(kSectionTitles[index], kSectionSubtitles[index]);
            });

    connect(dashboardPage, &DashboardPage::startWorkflowRequested,
            this, [=](Workflow &workflow) {
                emit requestOutputPage(workflow);
            });

    connect(dashboardPage, &DashboardPage::reportRequested,
            this, [=](const Workflow &workflow) {
                emit reportRequested(workflow);
            });
}

void InputWindow::addOutputPage(QWidget *page)
{
    outputPage = page;
    stack->addWidget(page);
}

void InputWindow::showOutputPage()
{
    if (!outputPage)
        return;
    stack->setCurrentWidget(outputPage);
    sidebar->clearSelection();
}

void InputWindow::setNavigationLocked(bool locked)
{
    sidebar->setEnabled(!locked);
}

void InputWindow::showPage(int index)
{
    stack->setCurrentIndex(index);
    sidebar->setCurrentIndex(index);
    emit sectionChanged(kSectionTitles[index], kSectionSubtitles[index]);
}

void InputWindow::showDashboard()
{
    qDebug() << "[InputWindow] showDashboard called";
    stack->setCurrentIndex(0);
    sidebar->setCurrentIndex(0);
    emit sectionChanged(kSectionTitles[0], kSectionSubtitles[0]);
}
