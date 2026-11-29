#include "OutputWindow.h"
#include "AppPaths.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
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
    stacked->addWidget(workflowPage);
    stacked->addWidget(resultPage);
    mainLayout->addWidget(stacked, 1);

    connect(workflowPage, &WorkflowPage::sessionFinished, this, &OutputWindow::sessionFinished);
    connect(resultPage, &ResultPage::backRequested, this, [this]() {
        stacked->setCurrentWidget(workflowPage);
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
    stacked->setCurrentWidget(workflowPage);
    workflowPage->start(*workflow);
    emit sectionChanged("Focus Session", QString::fromStdString(workflow->getName()));
}

void OutputWindow::showReportForWorkflow(const Workflow &wf)
{
    workflow = std::make_unique<Workflow>(wf);
    resultPage->setWorkflowName(QString::fromStdString(workflow->getName()));
    loadResults();
    stacked->setCurrentWidget(resultPage);
    emit sectionChanged("Session Report", QString::fromStdString(workflow->getName()));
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
        resultPage->showMessage("Session data is missing.");
        return;
    }

    const QString logFile = logFileFor(*workflow);
    if (logFile.isEmpty()) {
        resultPage->showMessage("No activity was recorded for this session.");
        return;
    }

    try {
        EfficiencyMeter meter(logFile.toStdString(), workflow->getApps());
        meter.analyze();
        if (meter.events().empty()) {
            resultPage->showMessage("No activity was recorded for this session.");
            return;
        }

        SessionData session = buildSessionData(meter);
        GraphicGenerator generator;
        SessionCharts charts = generator.generateCharts(session);
        saveChartsToDisk(charts, QString::fromStdString(workflow->fileStamp()));

        resultPage->showResults(meter.appUsage(), meter.attention(), logFile,
                                workflow->getApps(), charts);
    } catch (const std::exception &ex) {
        qWarning() << "[OutputWindow] Failed to analyze log:" << ex.what();
        resultPage->showMessage(QString("Analysis failed: %1").arg(ex.what()));
    }
}

SessionData OutputWindow::buildSessionData(const EfficiencyMeter &meter) const
{
    SessionData data;
    for (const auto &pair : meter.totalsByApp())
        data.totalUsage[pair.first] = static_cast<long>(pair.second);

    data.events.reserve(meter.events().size());
    for (const auto &ev : meter.events())
        data.events.push_back({ev.appName.empty() ? ev.windowClass : ev.appName,
                               static_cast<long>(ev.durationMs)});

    const auto usage = meter.appUsage();
    data.listedAppsTime = usage.listedTime;
    data.unlistedAppsTime = usage.unlistedTime;
    data.listedAppsPercent = usage.listedPercent;
    data.unlistedAppsPercent = usage.unlistedPercent;

    const auto att = meter.attention();
    data.distractionCount = att.distractionCount;
    data.longestDistraction = att.longestDistractionMs / 1000;
    data.longestFocus = att.longestFocusMs / 1000;
    return data;
}

void OutputWindow::saveChartsToDisk(const SessionCharts &charts, const QString &stamp)
{
    const QString resultsDir = AppPaths::resultsDir();
    auto saveOne = [&](const QString &name, const std::string &svg) {
        QFile f(resultsDir + "/" + stamp + "_" + name + ".svg");
        if (f.open(QIODevice::WriteOnly))
            f.write(QByteArray::fromStdString(svg));
    };
    saveOne("usage", charts.usageTable.svgContent);
    saveOne("timeline", charts.timeline.svgContent);
    saveOne("pie", charts.pieChart.svgContent);
    saveOne("attention", charts.statsBox.svgContent);
}
