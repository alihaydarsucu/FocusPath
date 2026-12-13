#include "OutputWindow.h"
#include "Theme.h"
#include "AppPaths.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QVBoxLayout>

#include <limits>

OutputWindow::OutputWindow(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    stacked = new QStackedWidget(this);
    workflowPage = new WorkflowPage();
    resultPage = new ResultPage();
    workflowScroll = Theme::scrollable(workflowPage);
    stacked->addWidget(workflowScroll);
    stacked->addWidget(resultPage);
    mainLayout->addWidget(stacked, 1);

    connect(workflowPage, &WorkflowPage::sessionFinished, this, &OutputWindow::sessionFinished);
    connect(resultPage, &ResultPage::backRequested, this, [this]() {
        stacked->setCurrentWidget(workflowScroll);
        emit backToDashboardRequested();
    });
}

void OutputWindow::setFocusProvider(std::function<FocusInfo()> provider)
{
    workflowPage->setFocusProvider(std::move(provider));
}

void OutputWindow::startSession(const Workflow &session)
{
    workflow = std::make_unique<Workflow>(session);
    stacked->setCurrentWidget(workflowScroll);
    workflowPage->start(*workflow);
    emit sectionChanged(tr("Focus Session"), QString::fromStdString(workflow->getName()));
}

void OutputWindow::showReportForWorkflow(const Workflow &wf)
{
    workflow = std::make_unique<Workflow>(wf);
    resultPage->setWorkflowName(QString::fromStdString(workflow->getName()));
    loadResults();
    stacked->setCurrentWidget(resultPage);
    emit sectionChanged(tr("Session Report"), QString::fromStdString(workflow->getName()));
}

QString OutputWindow::logFileFor(const Workflow &wf) const
{
    // Sessions recorded since 0.2 name their log explicitly.
    if (!wf.getLogFile().empty()) {
        const QString path = AppPaths::logsDir() + "/" + QString::fromStdString(wf.getLogFile());
        return QFileInfo::exists(path) ? path : QString();
    }
    return findLogByTimestamp(wf);
}

// Legacy sessions: pick the log whose name is closest to the session start,
// but never a log from a different time of day.
QString OutputWindow::findLogByTimestamp(const Workflow &wf) const
{
    const QDateTime target = QDateTime::fromString(QString::fromStdString(wf.getDate()),
                                                   "yyyy-MM-dd HH:mm:ss");
    if (!target.isValid())
        return {};

    QDir dir(AppPaths::logsDir());
    QString best;
    qint64 bestDiff = std::numeric_limits<qint64>::max();
    for (const QFileInfo &fi : dir.entryInfoList({"window_log_*.jsonl"}, QDir::Files)) {
        const QDateTime dt = QDateTime::fromString(fi.completeBaseName().mid(11), "yyyy-MM-dd_HH-mm");
        if (!dt.isValid() || fi.size() == 0)
            continue;
        const qint64 diff = qAbs(dt.secsTo(target));
        if (diff < bestDiff) {
            bestDiff = diff;
            best = fi.absoluteFilePath();
        }
    }
    return bestDiff <= 120 ? best : QString();
}

void OutputWindow::loadResults()
{
    if (!workflow) {
        resultPage->showMessage(tr("Session data is missing."));
        return;
    }

    const QString logFile = logFileFor(*workflow);
    if (logFile.isEmpty()) {
        resultPage->showMessage(tr("No activity was recorded for this session."));
        return;
    }

    try {
        const SessionReport report = SessionReport::fromLog(logFile, workflow->getApps());
        if (report.isEmpty() || report.trackedMs == report.awayMs) {
            resultPage->showMessage(tr("No app activity was recorded for this session."));
            return;
        }
        resultPage->showReport(*workflow, report);
    } catch (const std::exception &ex) {
        qWarning() << "[OutputWindow] Failed to analyze log:" << ex.what();
        resultPage->showMessage(tr("Analysis failed: %1").arg(ex.what()));
    }
}
