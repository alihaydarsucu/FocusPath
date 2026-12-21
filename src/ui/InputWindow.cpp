#include "InputWindow.h"

#include "Sidebar.h"
#include "Theme.h"
#include "DashboardPage.h"
#include "WorkflowSetupPage.h"
#include "HistoryPage.h"
#include "TemplatesPage.h"

#include <QDebug>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QStackedWidget>

namespace {
const char *kSectionTitles[] = {
    QT_TRANSLATE_NOOP("InputWindow", "Dashboard"), QT_TRANSLATE_NOOP("InputWindow", "Workflow Setup"),
    QT_TRANSLATE_NOOP("InputWindow", "History"), QT_TRANSLATE_NOOP("InputWindow", "Templates")
};
const char *kSectionSubtitles[] = {
    QT_TRANSLATE_NOOP("InputWindow", "Your focus at a glance"),
    QT_TRANSLATE_NOOP("InputWindow", "Build and start a focus session"),
    QT_TRANSLATE_NOOP("InputWindow", "Past sessions and weekly trends"),
    QT_TRANSLATE_NOOP("InputWindow", "Saved workflows"),
};
} // namespace

void InputWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    sidebar->setCompact(width() < Theme::Metrics::compactBelow);
}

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
    stack->addWidget(Theme::scrollable(workflowPage));
    stack->addWidget(Theme::scrollable(historyPage));
    stack->addWidget(templatesPage);
    stack->setCurrentIndex(0);

    layout->addWidget(sidebar);
    layout->addWidget(stack, 1);

    // Navigation ---------------------------------------------------------
    connect(sidebar, &Sidebar::pageRequested, this, [=](int index) {
        qDebug() << "[InputWindow] Sidebar requested page" << index;
        stack->setCurrentIndex(index);
        emit sectionChanged(tr(kSectionTitles[index]), tr(kSectionSubtitles[index]));
    });

    connect(workflowPage, &WorkflowSetupPage::startWorkflow,
            this, [=](Workflow &workflow) {
                emit requestOutputPage(workflow);
            });

    connect(templatesPage, &TemplatesPage::startWorkflow,
            this, [=](Workflow &workflow) {
                emit requestOutputPage(workflow);
            });

    connect(templatesPage, &TemplatesPage::newTemplateRequested, this,
            [this] { openTemplateEditor(nullptr); });
    connect(templatesPage, &TemplatesPage::editTemplateRequested, this,
            [this](const Workflow &workflow) { openTemplateEditor(&workflow); });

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
        emit sectionChanged(tr(kSectionTitles[0]), tr(kSectionSubtitles[0]));
    });

    connect(dashboardPage, &DashboardPage::pageRequested,
            this, [=](int index) {
                qDebug() << "[InputWindow] Dashboard requested page" << index;
                stack->setCurrentIndex(index);
                sidebar->setCurrentIndex(index);
                if (index >= 0 && index < 4)
                    emit sectionChanged(tr(kSectionTitles[index]), tr(kSectionSubtitles[index]));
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

void InputWindow::openTemplateEditor(const Workflow *existing)
{
    // Its own page, so a half-filled session setup is left alone. It lives
    // until another page is shown.
    auto *editor = new WorkflowSetupPage(nullptr, true);
    if (existing)
        editor->loadTemplateWorkflow(*existing);
    QWidget *page = Theme::scrollable(editor);
    stack->addWidget(page);
    stack->setCurrentWidget(page);
    connect(stack, &QStackedWidget::currentChanged, page, &QObject::deleteLater);
    connect(editor, &WorkflowSetupPage::backToDashboard, this, [this] { showPage(3); });
    connect(editor, &WorkflowSetupPage::templateSaved, this, [this] { showPage(3); });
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
    emit sectionChanged(tr(kSectionTitles[index]), tr(kSectionSubtitles[index]));
}

void InputWindow::showDashboard()
{
    qDebug() << "[InputWindow] showDashboard called";
    stack->setCurrentIndex(0);
    sidebar->setCurrentIndex(0);
    emit sectionChanged(tr(kSectionTitles[0]), tr(kSectionSubtitles[0]));
}
