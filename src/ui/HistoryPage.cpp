#include "HistoryPage.h"
#include "AppPaths.h"
#include "Theme.h"
#include "IconProvider.h"
#include "FocusHeatmap.h"
#include "PeriodNavigator.h"
#include "SessionReport.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>
#include <QDate>
#include <QDateTime>
#include <QLocale>
#include <QFileInfo>
#include <QFrame>
#include <QFile>
#include <QMessageBox>
#include <QMenu>
#include <QMouseEvent>
#include <QTimer>
#include <algorithm>

namespace {

/// Workflow timestamps are stored as "yyyy-MM-dd HH:mm:ss"; a QDate can only
/// parse the date part, so round-trip through QDateTime first.
QDate workflowDate(const Workflow &wf)
{
    return QDateTime::fromString(QString::fromStdString(wf.getDate()),
                                 "yyyy-MM-dd HH:mm:ss").date();
}

QString formatMinutes(long long minutes)
{
    const long long h = minutes / 60;
    const long long m = minutes % 60;
    if (h > 0)
        return m > 0 ? QCoreApplication::translate("Duration", "%1h %2m").arg(h).arg(m)
                     : QCoreApplication::translate("Duration", "%1h").arg(h);
    return QCoreApplication::translate("Duration", "%1m").arg(m);
}

} // namespace

HistoryPage::HistoryPage(QWidget *parent)
    : QWidget(parent), currentDateFilter(0), totalFocusTimeMs(0), averageEfficiency(0)
{
    setupUI();
    loadWorkflowHistory();
    calculateWeeklyStats();
    displayWeeklyOverview();

    // Defer session list population to ensure widget is fully initialized
    QTimer::singleShot(0, this, &HistoryPage::filterAndDisplaySessions);
}

void HistoryPage::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(28, 24, 28, 28);
    mainLayout->setSpacing(18);

    // Header section.
    QVBoxLayout *titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(2);

    QLabel *title = new QLabel(tr("History"));
    title->setProperty("role", "heading");

    QLabel *subtitle = new QLabel(tr("Review your focus time and browse past sessions."));
    subtitle->setProperty("role", "subtitle");

    titleLayout->addWidget(title);
    titleLayout->addWidget(subtitle);
    mainLayout->addLayout(titleLayout);

    // Weekly overview card.
    QFrame *weeklyFrame = new QFrame();
    weeklyFrame->setProperty("card", true);
    QVBoxLayout *weeklyLayout = new QVBoxLayout(weeklyFrame);
    weeklyLayout->setContentsMargins(20, 18, 20, 20);
    weeklyLayout->setSpacing(10);

    QHBoxLayout *weeklyHeaderLayout = new QHBoxLayout();
    weekNav = new PeriodNavigator();
    connect(weekNav, &PeriodNavigator::changed, this, [this]() {
        calculateWeeklyStats();
        displayWeeklyOverview();
    });

    totalFocusTimeLabel = new QLabel("0h 0m");
    totalFocusTimeLabel->setProperty("role", "metric");

    weeklyHeaderLayout->addWidget(weekNav);
    weeklyHeaderLayout->addStretch();
    weeklyHeaderLayout->addWidget(totalFocusTimeLabel);
    weeklyLayout->addLayout(weeklyHeaderLayout);
    weeklyLayout->addSpacing(4);

    heatmap = new FocusHeatmap();
    weeklyLayout->addWidget(heatmap);

    mainLayout->addWidget(weeklyFrame);

    // Search and filter section.
    QHBoxLayout *controlsLayout = new QHBoxLayout();
    controlsLayout->setSpacing(10);

    searchBox = new QLineEdit();
    searchBox->setPlaceholderText(tr("Search sessions…"));
    searchBox->setClearButtonEnabled(true);
    searchBox->setFixedHeight(36);
    searchBox->setMaximumWidth(340);
    searchBox->addAction(IconProvider::tintedIcon("edit-find-symbolic",
                                                  Theme::textMuted(), 16),
                         QLineEdit::LeadingPosition);
    connect(searchBox, &QLineEdit::textChanged, this, &HistoryPage::onSearchTextChanged);

    QLabel *filterLabel = new QLabel(tr("Period"));
    filterLabel->setProperty("role", "dim");

    dateFilterCombo = new QComboBox();
    dateFilterCombo->addItem(tr("Last 7 days"));
    dateFilterCombo->addItem(tr("Last 30 days"));
    dateFilterCombo->addItem(tr("All time"));
    dateFilterCombo->setFixedHeight(36);
    dateFilterCombo->setFixedWidth(160);
    dateFilterCombo->setCursor(Qt::PointingHandCursor);
    connect(dateFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &HistoryPage::onDateFilterChanged);

    // Clearing everything is rare: keep it in an overflow menu, not on show.
    historyMenuButton = new QPushButton();
    historyMenuButton->setProperty("variant", "flat");
    historyMenuButton->setFixedSize(36, 36);
    historyMenuButton->setCursor(Qt::PointingHandCursor);
    historyMenuButton->setToolTip(tr("More options"));
    historyMenuButton->setAccessibleName(tr("More options"));
    historyMenuButton->setIcon(IconProvider::tintedIcon("view-more-symbolic",
                                                        Theme::textSecondary(), 16));
    historyMenuButton->setIconSize(QSize(16, 16));
    historyMenuButton->setStyleSheet("QPushButton::menu-indicator { image:none; width:0; }");
    QMenu *historyMenu = new QMenu(historyMenuButton);
    QAction *clearAction = historyMenu->addAction(
        IconProvider::tintedIcon("user-trash-symbolic", Theme::destructiveText(), 16),
        tr("Clear history…"));
    connect(clearAction, &QAction::triggered, this, &HistoryPage::onClearHistoryRequested);
    historyMenuButton->setMenu(historyMenu);

    controlsLayout->addWidget(searchBox);
    controlsLayout->addStretch();
    controlsLayout->addWidget(filterLabel);
    controlsLayout->addWidget(dateFilterCombo);
    controlsLayout->addWidget(historyMenuButton);
    mainLayout->addLayout(controlsLayout);

    // Sessions list section.
    QLabel *sessionsTitle = new QLabel(tr("Sessions"));
    sessionsTitle->setProperty("role", "section");
    mainLayout->addWidget(sessionsTitle);

    scrollArea = new QScrollArea();
    scrollArea->setMinimumHeight(180); // two sessions; the page scrolls in short windows
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    sessionsContainer = new QWidget();
    QVBoxLayout *containerLayout = new QVBoxLayout(sessionsContainer);
    containerLayout->setContentsMargins(0, 0, 0, 0);
    containerLayout->setSpacing(10);

    sessionsLayout = new QGridLayout();
    sessionsLayout->setContentsMargins(0, 0, 0, 0);
    sessionsLayout->setSpacing(10);
    sessionsLayout->setColumnStretch(0, 1);

    containerLayout->addLayout(sessionsLayout);
    containerLayout->addStretch();

    scrollArea->setWidget(sessionsContainer);
    mainLayout->addWidget(scrollArea, 1);
}

void HistoryPage::loadWorkflowHistory() {
    QString workflowsDir = AppPaths::workflowsDir();
    QDir dir(workflowsDir);

    if (!dir.exists()) {
        qWarning() << "Workflows directory not found:" << workflowsDir;
        return;
    }

    QStringList files = dir.entryList(QStringList() << "*.json", QDir::Files);

    allWorkflows.clear();
    workflowFileMap.clear();

    for (const QString &fileName : files) {
        QString filePath = dir.filePath(fileName);

        try {
            Workflow wf = Workflow::loadWorkflowFromFile(filePath);
            if (wf.getIsFavorite())
                continue; // templates live on the Templates page
            allWorkflows.append(wf);
            workflowFileMap[QString::fromStdString(wf.getDate())] = filePath;
        } catch (const std::exception &e) {
            qWarning() << "Failed to load workflow:" << fileName << "-" << e.what();
        }
    }
    std::sort(allWorkflows.begin(), allWorkflows.end(), [](const Workflow &a, const Workflow &b) {
        return a.getDate() > b.getDate(); // newest first
    });
}

void HistoryPage::calculateWeeklyStats() {
    const QDate weekStart = weekNav->weekStart();
    const QDate today = weekNav->weekEnd();

    totalFocusTimeMs = 0;

    for (const Workflow &wf : allWorkflows) {
        const QDate wfDate = workflowDate(wf);
        if (wfDate.isValid() && wfDate >= weekStart && wfDate <= today) {
            totalFocusTimeMs += wf.sessionMinutes() * 60 * 1000;
        }
    }

    totalFocusTimeLabel->setText(formatMinutes(totalFocusTimeMs / 60000));
}

void HistoryPage::displayWeeklyOverview() {
    // Hour-by-hour focus for the selected week, from each session's log.
    const QDate weekStart = weekNav->weekStart();
    QVector<FocusHeatmap::Cell> cells(7 * 24);

    for (const Workflow &wf : allWorkflows) {
        const QDateTime start = QDateTime::fromString(QString::fromStdString(wf.getDate()),
                                                      "yyyy-MM-dd HH:mm:ss");
        const int day = weekStart.daysTo(start.date());
        if (!start.isValid() || day < 0 || day > 6 || wf.getLogFile().empty())
            continue;

        const QString log = AppPaths::logsDir() + "/" + QString::fromStdString(wf.getLogFile());
        if (!segmentCache.contains(log)) {
            QVector<SessionSegment> segments;
            if (QFileInfo::exists(log)) {
                try {
                    segments = SessionReport::fromLog(log, wf.getApps()).segments;
                } catch (const std::exception &e) {
                    qWarning() << "[History] Could not read" << log << e.what();
                }
            }
            segmentCache.insert(log, segments);
        }

        // Walk the session and split each segment at hour boundaries.
        QDateTime t = start;
        for (const SessionSegment &seg : segmentCache.value(log)) {
            qint64 left = seg.ms;
            while (left > 0) {
                const QDateTime nextHour(t.date(), QTime(t.time().hour(), 0));
                const qint64 room = t.msecsTo(nextHour.addSecs(3600));
                const qint64 part = qMin(left, qMax<qint64>(1, room));
                const int d = weekStart.daysTo(t.date());
                if (d >= 0 && d < 7 && seg.kind != SessionSegment::Away) {
                    FocusHeatmap::Cell &c = cells[d * 24 + t.time().hour()];
                    (seg.kind == SessionSegment::OnTask ? c.onMs : c.offMs) += part;
                }
                t = t.addMSecs(part);
                left -= part;
            }
        }
    }

    const int todayRow = weekNav->isCurrentWeek() ? QDate::currentDate().dayOfWeek() - 1 : -1;
    heatmap->setData(weekStart, cells, todayRow);
}

void HistoryPage::displaySessionsList() {
    if (!sessionsLayout) {
        qWarning() << "sessionsLayout is null!";
        return;
    }

    // Clear existing items
    while (sessionsLayout->count() > 0) {
        QLayoutItem *item = sessionsLayout->takeAt(0);
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }

    if (filteredWorkflows.isEmpty()) {
        QFrame *empty = new QFrame();
        empty->setProperty("card", true);
        empty->setMinimumHeight(180);
        QVBoxLayout *emptyLayout = new QVBoxLayout(empty);
        emptyLayout->setAlignment(Qt::AlignCenter);
        emptyLayout->setSpacing(8);

        QLabel *emptyIcon = new QLabel();
        emptyIcon->setPixmap(IconProvider::tintedPixmap("document-open-recent-symbolic",
                                                        Theme::textMuted(), 32));
        emptyIcon->setAlignment(Qt::AlignCenter);

        QLabel *emptyLabel = new QLabel(tr("No sessions found"));
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet(
            QString("font-size:15px; font-weight:600; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));

        QLabel *emptyHint = new QLabel(tr("Try a wider date range or start a new session."));
        emptyHint->setAlignment(Qt::AlignCenter);
        emptyHint->setProperty("role", "dim");

        emptyLayout->addWidget(emptyIcon);
        emptyLayout->addWidget(emptyLabel);
        emptyLayout->addWidget(emptyHint);
        sessionsLayout->addWidget(empty, 0, 0);
        return;
    }

    int row = 0;
    for (int index = 0; index < filteredWorkflows.size(); ++index) {
        Workflow &wf = filteredWorkflows[index];
        const QString name = QString::fromStdString(wf.getName());
        const QString dateStr = QString::fromStdString(wf.getDate());
        const QDate wfDate = workflowDate(wf);

        QFrame *sessionFrame = new QFrame();
        sessionFrame->setProperty("card", true);
        sessionFrame->setProperty("interactive", true);
        // Natural height only; extra space must not stretch a single result.
        sessionFrame->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        sessionFrame->setCursor(Qt::PointingHandCursor);
        sessionFrame->setToolTip(tr("Open report"));
        // A click anywhere on the card opens its report (see eventFilter).
        sessionFrame->setProperty("sessionIndex", index);
        sessionFrame->installEventFilter(this);

        QHBoxLayout *sessionLayout = new QHBoxLayout(sessionFrame);
        sessionLayout->setContentsMargins(16, 12, 16, 12);
        sessionLayout->setSpacing(16);

        // Date and time.
        QVBoxLayout *dateTimeLayout = new QVBoxLayout();
        dateTimeLayout->setSpacing(2);
        QLabel *dateLabel = new QLabel(
            wfDate.isValid() ? QLocale().toString(wfDate, "d MMM") : "—");
        dateLabel->setStyleSheet(
            QString("font-size:13px; font-weight:600; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));
        QLabel *timeLabel = new QLabel(dateStr.mid(11, 5));
        timeLabel->setProperty("role", "dim");
        dateTimeLayout->addWidget(dateLabel);
        dateTimeLayout->addWidget(timeLabel);
        dateTimeLayout->addStretch();
        sessionLayout->addLayout(dateTimeLayout);

        // Session badge.
        QFrame *iconCircle = new QFrame();
        iconCircle->setFixedSize(46, 46);
        iconCircle->setStyleSheet(Theme::badgeFrameCss(12));

        QLabel *iconLabel = new QLabel();
        iconLabel->setAlignment(Qt::AlignCenter);
        const QString emoji = QString::fromStdString(wf.getIcon());
        const QString badge = emoji.isEmpty() ? name.left(1).toUpper() : emoji;
        iconLabel->setText(badge);
        iconLabel->setStyleSheet(Theme::badgeTextCss(badge, 22));
        QVBoxLayout *iconLayout = new QVBoxLayout(iconCircle);
        iconLayout->setContentsMargins(0, 0, 0, 0);
        iconLayout->addWidget(iconLabel);
        sessionLayout->addWidget(iconCircle);

        // Name + apps.
        QVBoxLayout *contentLayout = new QVBoxLayout();
        contentLayout->setSpacing(3);
        QLabel *nameLabel = new QLabel(name);
        nameLabel->setStyleSheet(
            QString("font-size:15px; font-weight:600; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));

        const auto &apps = wf.getApps();
        QString appsStr;
        if (apps.empty()) {
            appsStr = tr("No apps tracked");
        } else {
            const size_t shown = std::min<size_t>(3, apps.size());
            for (size_t i = 0; i < shown; ++i) {
                appsStr += QString::fromStdString(apps[i]);
                if (i + 1 < shown)
                    appsStr += " • ";
            }
            if (apps.size() > shown)
                appsStr += QString(" +%1").arg(apps.size() - shown);
        }
        QLabel *appsLabel = new QLabel(appsStr);
        appsLabel->setProperty("role", "dim");
        contentLayout->addWidget(nameLabel);
        contentLayout->addWidget(appsLabel);
        contentLayout->addStretch();
        sessionLayout->addLayout(contentLayout, 1);

        // Duration.
        QLabel *durationLabel = new QLabel(formatMinutes(wf.sessionMinutes()));
        durationLabel->setStyleSheet(
            QString("font-size:14px; font-weight:600; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));
        sessionLayout->addWidget(durationLabel);

        // Report button.
        QPushButton *viewButton = new QPushButton(tr("Report"));
        viewButton->setProperty("variant", "flat");
        viewButton->setCursor(Qt::PointingHandCursor);
        connect(viewButton, &QPushButton::clicked, this, [this, wf]() {
            emit viewReportRequested(wf);
        });
        sessionLayout->addWidget(viewButton);

        // Start button.
        QPushButton *startButton = new QPushButton(tr("Start"));
        startButton->setProperty("variant", "start");
        startButton->setCursor(Qt::PointingHandCursor);
        connect(startButton, &QPushButton::clicked, this, [this, wf]() {
            activeWorkflowFromHistory = std::make_unique<Workflow>(wf);
            emit startWorkflow(*activeWorkflowFromHistory);
        });
        sessionLayout->addWidget(startButton);

        // Delete button.
        QPushButton *deleteButton = new QPushButton();
        deleteButton->setProperty("variant", "flat");
        deleteButton->setFixedSize(32, 32);
        deleteButton->setCursor(Qt::PointingHandCursor);
        deleteButton->setToolTip(tr("Delete session"));
        deleteButton->setAccessibleName(tr("Delete session"));
        deleteButton->setIcon(IconProvider::tintedIcon("user-trash-symbolic",
                                                       Theme::textSecondary(), 16));
        deleteButton->setIconSize(QSize(16, 16));
        connect(deleteButton, &QPushButton::clicked, this, [this, wf]() {
            onDeleteSessionRequested(wf);
        });
        sessionLayout->addWidget(deleteButton);

        sessionsLayout->addWidget(sessionFrame, row, 0);
        row++;
    }
}

void HistoryPage::filterAndDisplaySessions() {
    filteredWorkflows.clear();

    QDate today = QDate::currentDate();
    QDate filterDate;

    switch (currentDateFilter) {
        case 0:  // Last 7 days
            filterDate = today.addDays(-7);
            break;
        case 1:  // Last 30 days
            filterDate = today.addDays(-30);
            break;
        case 2:  // All time
            filterDate = QDate(1900, 1, 1);
            break;
        default:
            filterDate = today.addDays(-7);
    }

    for (const Workflow &wf : allWorkflows) {
        const QDate wfDate = workflowDate(wf);

        if (wfDate.isValid() && wfDate < filterDate)
            continue;

        if (!currentSearchText.isEmpty()) {
            const QString workflowName = QString::fromStdString(wf.getName());
            if (!workflowName.contains(currentSearchText, Qt::CaseInsensitive))
                continue;
        }

        filteredWorkflows.append(wf);
    }

    displaySessionsList();
}

bool HistoryPage::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::MouseButtonRelease) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        auto *frame = qobject_cast<QWidget *>(watched);
        const QVariant index = watched->property("sessionIndex");
        if (mouse->button() == Qt::LeftButton && frame && index.isValid()
            && frame->rect().contains(mouse->position().toPoint())) {
            const int i = index.toInt();
            if (i >= 0 && i < filteredWorkflows.size()) {
                emit viewReportRequested(filteredWorkflows[i]);
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

void HistoryPage::onSearchTextChanged(const QString &text) {
    currentSearchText = text;
    filterAndDisplaySessions();
}

void HistoryPage::onDateFilterChanged(int index) {
    currentDateFilter = index;
    filterAndDisplaySessions();
}

void HistoryPage::onSessionClicked(const Workflow &workflow) {
    qDebug() << "Session clicked:" << QString::fromStdString(workflow.getName());
}

void HistoryPage::removeSessionFiles(const Workflow &workflow) {
    const QString path = workflowFileMap.value(QString::fromStdString(workflow.getDate()));
    if (!path.isEmpty() && !QFile::remove(path))
        qWarning() << "[History] Could not delete" << path;

    // Each session writes its own log; keep it only if another session still uses it.
    const std::string logFile = workflow.getLogFile();
    if (logFile.empty())
        return;
    for (const Workflow &other : allWorkflows) {
        if (other.getDate() != workflow.getDate() && other.getLogFile() == logFile)
            return;
    }
    const QString log = AppPaths::logsDir() + "/" + QString::fromStdString(logFile);
    if (QFileInfo::exists(log) && !QFile::remove(log))
        qWarning() << "[History] Could not delete" << log;
}

void HistoryPage::onDeleteSessionRequested(const Workflow &workflow) {
    QMessageBox msg(this);
    msg.setWindowTitle(tr("Delete session"));
    msg.setText(tr("Delete the session \u201c%1\u201d?")
                    .arg(QString::fromStdString(workflow.getName())));
    msg.setInformativeText(tr("Its report and activity log are removed. This can't be undone."));
    msg.setIcon(QMessageBox::Warning);
    QPushButton *yesBtn = msg.addButton(tr("Delete"), QMessageBox::DestructiveRole);
    msg.addButton(tr("Cancel"), QMessageBox::RejectRole);
    msg.exec();
    if (msg.clickedButton() != yesBtn)
        return;

    removeSessionFiles(workflow);
    refreshHistory();
}

void HistoryPage::onClearHistoryRequested() {
    if (allWorkflows.isEmpty()) {
        QMessageBox::information(this, tr("Clear history"), tr("There are no sessions to delete."));
        return;
    }

    QMessageBox msg(this);
    msg.setWindowTitle(tr("Clear history"));
    msg.setText(tr("Delete all %n session(s)?", nullptr, allWorkflows.size()));
    msg.setInformativeText(tr("Every past session, its report and activity log are removed. "
                              "Templates are kept. This can't be undone."));
    msg.setIcon(QMessageBox::Warning);
    QPushButton *yesBtn = msg.addButton(tr("Delete all"), QMessageBox::DestructiveRole);
    msg.addButton(tr("Cancel"), QMessageBox::RejectRole);
    msg.exec();
    if (msg.clickedButton() != yesBtn)
        return;

    const QVector<Workflow> sessions = allWorkflows;
    allWorkflows.clear(); // no shared-log checks needed: everything goes
    for (const Workflow &wf : sessions)
        removeSessionFiles(wf);
    refreshHistory();
}

void HistoryPage::refreshHistory() {
    segmentCache.clear();
    loadWorkflowHistory();
    calculateWeeklyStats();
    displayWeeklyOverview();
    filterAndDisplaySessions();
}

long long HistoryPage::getTotalFocusTime() const {
    return totalFocusTimeMs;
}

int HistoryPage::calculateAverageEfficiency() const {
    return averageEfficiency;
}

double HistoryPage::getEfficiencyForWorkflow(const Workflow &workflow) const {
    // This would require analyzing log files for the specific workflow
    // For now, returning 0 as placeholder
    Q_UNUSED(workflow);
    return 0.0;
}
