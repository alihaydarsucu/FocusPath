#include "HistoryPage.h"
#include "AppPaths.h"
#include "Theme.h"
#include "IconProvider.h"
#include "WeeklyBarChart.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDir>
#include <QCoreApplication>
#include <QDebug>
#include <QDate>
#include <QDateTime>
#include <QFrame>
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

QColor colorForWorkflow(const QString &name)
{
    const QString lower = name.toLower();
    if (lower.contains("code") || lower.contains("program")) return QColor(50, 50, 50);
    if (lower.contains("design"))                             return QColor(255, 87, 34);
    if (lower.contains("read"))                               return QColor(255, 193, 7);
    if (lower.contains("email") || lower.contains("mail"))    return QColor(66, 133, 244);

    const QColor palette[] = {
        QColor(102, 187, 106), QColor(66, 133, 244), QColor(171, 71, 188),
        QColor(255, 112, 67),  QColor(38, 166, 154)
    };
    return palette[qHash(name) % 5];
}

QString formatMinutes(long long minutes)
{
    const long long h = minutes / 60;
    const long long m = minutes % 60;
    if (h > 0)
        return m > 0 ? QString("%1h %2m").arg(h).arg(m) : QString("%1h").arg(h);
    return QString("%1m").arg(m);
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

    QLabel *title = new QLabel("History");
    title->setProperty("role", "heading");

    QLabel *subtitle = new QLabel("Review your focus time and browse past sessions.");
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
    QLabel *weeklyTitle = new QLabel("This week");
    weeklyTitle->setProperty("role", "section");

    totalFocusTimeLabel = new QLabel("0h 0m");
    totalFocusTimeLabel->setStyleSheet(
        QString("font-size:26px; font-weight:800; color:%1;")
            .arg(Theme::hex(Theme::accent())));

    weeklyHeaderLayout->addWidget(weeklyTitle);
    weeklyHeaderLayout->addStretch();
    weeklyHeaderLayout->addWidget(totalFocusTimeLabel);
    weeklyLayout->addLayout(weeklyHeaderLayout);

    weeklyChart = new WeeklyBarChart();
    weeklyChart->setMinimumHeight(170);
    weeklyLayout->addWidget(weeklyChart);

    mainLayout->addWidget(weeklyFrame);

    // Search and filter section.
    QHBoxLayout *controlsLayout = new QHBoxLayout();
    controlsLayout->setSpacing(10);

    searchBox = new QLineEdit();
    searchBox->setPlaceholderText("Search sessions…");
    searchBox->setClearButtonEnabled(true);
    searchBox->setFixedHeight(36);
    searchBox->setMaximumWidth(340);
    searchBox->addAction(IconProvider::tintedIcon("edit-find-symbolic",
                                                  Theme::textMuted(), 16),
                         QLineEdit::LeadingPosition);
    connect(searchBox, &QLineEdit::textChanged, this, &HistoryPage::onSearchTextChanged);

    QLabel *filterLabel = new QLabel("Period");
    filterLabel->setProperty("role", "dim");

    dateFilterCombo = new QComboBox();
    dateFilterCombo->addItem("Last 7 days");
    dateFilterCombo->addItem("Last 30 days");
    dateFilterCombo->addItem("All time");
    dateFilterCombo->setFixedHeight(36);
    dateFilterCombo->setFixedWidth(160);
    dateFilterCombo->setCursor(Qt::PointingHandCursor);
    connect(dateFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &HistoryPage::onDateFilterChanged);

    controlsLayout->addWidget(searchBox);
    controlsLayout->addStretch();
    controlsLayout->addWidget(filterLabel);
    controlsLayout->addWidget(dateFilterCombo);
    mainLayout->addLayout(controlsLayout);

    // Sessions list section.
    QLabel *sessionsTitle = new QLabel("Sessions");
    sessionsTitle->setProperty("role", "section");
    mainLayout->addWidget(sessionsTitle);

    scrollArea = new QScrollArea();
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
    QDate today = QDate::currentDate();
    QDate weekStart = today.addDays(-(today.dayOfWeek() - 1));  // Monday of this week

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
    const QDate today = QDate::currentDate();
    const QDate weekStart = today.addDays(-(today.dayOfWeek() - 1)); // Monday

    QVector<double> minutesByDay(7, 0.0);
    for (const Workflow &wf : allWorkflows) {
        const QDate d = workflowDate(wf);
        if (!d.isValid())
            continue;
        const int offset = weekStart.daysTo(d);
        if (offset >= 0 && offset < 7)
            minutesByDay[offset] += wf.sessionMinutes();
    }

    const QStringList days = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    weeklyChart->setData(days, minutesByDay, "m", today.dayOfWeek() - 1);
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

        QLabel *emptyLabel = new QLabel("No sessions found");
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setStyleSheet(
            QString("font-size:15px; font-weight:700; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));

        QLabel *emptyHint = new QLabel("Try a wider date range or start a new session.");
        emptyHint->setAlignment(Qt::AlignCenter);
        emptyHint->setProperty("role", "dim");

        emptyLayout->addWidget(emptyIcon);
        emptyLayout->addWidget(emptyLabel);
        emptyLayout->addWidget(emptyHint);
        sessionsLayout->addWidget(empty, 0, 0);
        return;
    }

    int row = 0;
    for (Workflow &wf : filteredWorkflows) {
        const QString name = QString::fromStdString(wf.getName());
        const QString dateStr = QString::fromStdString(wf.getDate());
        const QDate wfDate = workflowDate(wf);

        QFrame *sessionFrame = new QFrame();
        sessionFrame->setProperty("card", true);
        sessionFrame->setProperty("interactive", true);
        // Natural height only; extra space must not stretch a single result.
        sessionFrame->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        sessionFrame->setCursor(Qt::PointingHandCursor);

        QHBoxLayout *sessionLayout = new QHBoxLayout(sessionFrame);
        sessionLayout->setContentsMargins(16, 12, 16, 12);
        sessionLayout->setSpacing(16);

        // Date and time.
        QVBoxLayout *dateTimeLayout = new QVBoxLayout();
        dateTimeLayout->setSpacing(2);
        QLabel *dateLabel = new QLabel(
            wfDate.isValid() ? wfDate.toString("dd MMM").toUpper() : "—");
        dateLabel->setStyleSheet(
            QString("font-size:13px; font-weight:700; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));
        QLabel *timeLabel = new QLabel(dateStr.mid(11, 5));
        timeLabel->setProperty("role", "dim");
        dateTimeLayout->addWidget(dateLabel);
        dateTimeLayout->addWidget(timeLabel);
        dateTimeLayout->addStretch();
        sessionLayout->addLayout(dateTimeLayout);

        // Colored icon badge.
        QFrame *iconCircle = new QFrame();
        iconCircle->setFixedSize(46, 46);
        iconCircle->setStyleSheet(
            QString("background:%1; border:none; border-radius:12px;")
                .arg(colorForWorkflow(name).name()));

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
            QString("font-size:15px; font-weight:700; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));

        const auto &apps = wf.getApps();
        QString appsStr;
        if (apps.empty()) {
            appsStr = "No apps tracked";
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
            QString("font-size:14px; font-weight:700; color:%1;")
                .arg(Theme::hex(Theme::accent())));
        sessionLayout->addWidget(durationLabel);

        // Report button.
        QPushButton *viewButton = new QPushButton("Report");
        viewButton->setProperty("variant", "flat");
        viewButton->setCursor(Qt::PointingHandCursor);
        connect(viewButton, &QPushButton::clicked, this, [this, wf]() {
            emit viewReportRequested(wf);
        });
        sessionLayout->addWidget(viewButton);

        // Start button.
        QPushButton *startButton = new QPushButton("Start");
        startButton->setProperty("variant", "suggested");
        startButton->setCursor(Qt::PointingHandCursor);
        connect(startButton, &QPushButton::clicked, this, [this, wf]() {
            activeWorkflowFromHistory = std::make_unique<Workflow>(wf);
            emit startWorkflow(*activeWorkflowFromHistory);
        });
        sessionLayout->addWidget(startButton);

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

void HistoryPage::onSearchTextChanged(const QString &text) {
    currentSearchText = text;
    filterAndDisplaySessions();
}

void HistoryPage::onDateFilterChanged(int index) {
    currentDateFilter = index;
    calculateWeeklyStats();
    displayWeeklyOverview();
    filterAndDisplaySessions();
}

void HistoryPage::onSessionClicked(const Workflow &workflow) {
    qDebug() << "Session clicked:" << QString::fromStdString(workflow.getName());
}

void HistoryPage::refreshHistory() {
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
