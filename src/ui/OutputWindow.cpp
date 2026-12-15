#include "OutputWindow.h"
#include "Theme.h"
#include "AppPaths.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QVBoxLayout>

#include <algorithm>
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
    connect(workflowPage, &WorkflowPage::workBlockCompleted, this, &OutputWindow::workBlockCompleted);
    connect(workflowPage, &WorkflowPage::nextBlockRequested, this, &OutputWindow::nextBlockRequested);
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

void OutputWindow::showPomodoroSummary(const QVector<Workflow> &blocks)
{
    if (blocks.isEmpty()) {
        resultPage->showMessage(tr("No activity was recorded for these sessions."));
        stacked->setCurrentWidget(resultPage);
        return;
    }

    SessionReport combined;
    QHash<QString, int> appIndex;
    QDateTime firstStart, prevStart;
    qint64 prevSpan = 0;
    long totalPlanned = 0;
    long totalElapsed = 0;
    QString firstDate;
    int parsed = 0;

    for (const Workflow &block : blocks) {
        const QString log = logFileFor(block);
        if (log.isEmpty())
            continue;
        SessionReport r;
        try {
            r = SessionReport::fromLog(log, block.getApps());
        } catch (const std::exception &ex) {
            qWarning() << "[OutputWindow] Failed to read block log:" << ex.what();
            continue;
        }
        if (r.isEmpty())
            continue;

        const QDateTime start = QDateTime::fromString(QString::fromStdString(block.getDate()),
                                                      "yyyy-MM-dd HH:mm:ss");
        // Keep the breaks between blocks as Away gaps so the timeline axis
        // stays aligned with wall-clock time; they are not added to awayMs.
        if (prevStart.isValid() && start.isValid()) {
            const qint64 gap = start.toMSecsSinceEpoch()
                               - (prevStart.toMSecsSinceEpoch() + prevSpan);
            if (gap > 0)
                combined.segments.push_back({QString(), QString(), gap, SessionSegment::Away});
        }
        if (!firstStart.isValid() && start.isValid())
            firstStart = start;
        if (firstDate.isEmpty())
            firstDate = QString::fromStdString(block.getDate());

        for (const SessionSegment &seg : r.segments)
            combined.segments.push_back(seg);
        prevStart = start;
        prevSpan = r.trackedMs;

        combined.usage.listedTime += r.usage.listedTime;
        combined.usage.unlistedTime += r.usage.unlistedTime;
        combined.attention.distractionCount += r.attention.distractionCount;
        combined.attention.longestFocusMs = qMax(combined.attention.longestFocusMs,
                                                 r.attention.longestFocusMs);
        combined.attention.longestDistractionMs = qMax(combined.attention.longestDistractionMs,
                                                       r.attention.longestDistractionMs);
        combined.awayMs += r.awayMs;
        combined.trackedMs += r.trackedMs;

        for (const AppTotal &a : r.apps) {
            const auto it = appIndex.constFind(a.app);
            if (it == appIndex.cend()) {
                appIndex.insert(a.app, combined.apps.size());
                combined.apps.push_back(a);
            } else {
                combined.apps[*it].ms += a.ms;
            }
        }
        totalPlanned += block.getDuration();
        totalElapsed += block.getElapsedSeconds();
        ++parsed;
    }

    if (parsed == 0) {
        workflow = std::make_unique<Workflow>(blocks.first());
        resultPage->setWorkflowName(QString::fromStdString(workflow->getName()));
        resultPage->showMessage(tr("No activity was recorded for these sessions."));
        stacked->setCurrentWidget(resultPage);
        emit sectionChanged(tr("Session Report"), QString::fromStdString(workflow->getName()));
        return;
    }

    const qint64 total = combined.usage.listedTime + combined.usage.unlistedTime;
    if (total > 0) {
        combined.usage.listedPercent = 100.0 * double(combined.usage.listedTime) / double(total);
        combined.usage.unlistedPercent = 100.0 - combined.usage.listedPercent;
    }
    std::sort(combined.apps.begin(), combined.apps.end(),
              [](const AppTotal &a, const AppTotal &b) { return a.ms > b.ms; });
    combined.logFile = AppPaths::logsDir();

    Workflow summary = blocks.first();
    summary.setDate(firstDate.toStdString());
    summary.setDuration(totalPlanned);
    summary.setElapsedSeconds(totalElapsed);
    summary.setLogFile("");
    workflow = std::make_unique<Workflow>(summary);
    resultPage->setWorkflowName(QString::fromStdString(workflow->getName()));
    resultPage->showReport(*workflow, combined);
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
