#include "DashboardPage.h"
#include "AppPaths.h"

#include "PeriodNavigator.h"
#include "WeeklyBarChart.h"
#include "Theme.h"
#include "IconProvider.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QScrollArea>
#include <QShowEvent>
#include <QTime>
#include <QVBoxLayout>
#include <algorithm>

namespace {

QString formatMinutes(long minutes)
{
    const long h = minutes / 60;
    const long m = minutes % 60;
    if (h > 0)
        return m > 0 ? QCoreApplication::translate("Duration", "%1h %2m").arg(h).arg(m)
                     : QCoreApplication::translate("Duration", "%1h").arg(h);
    return QCoreApplication::translate("Duration", "%1m").arg(m);
}

} // namespace

DashboardPage::DashboardPage(QWidget *parent)
    : QWidget(parent)
{
    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(28, 24, 28, 28);
    outer->setSpacing(24);

    // ---- Left column (scrollable) --------------------------------------
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *leftWrap = new QWidget();
    auto *left = new QVBoxLayout(leftWrap);
    left->setContentsMargins(0, 0, 0, 0);
    left->setSpacing(20);

    // Greeting.
    auto *greetingBox = new QWidget();
    auto *greetingLayout = new QVBoxLayout(greetingBox);
    greetingLayout->setContentsMargins(0, 0, 0, 0);
    greetingLayout->setSpacing(2);

    greetingLabel = new QLabel(greetingBox);
    greetingLabel->setProperty("role", "title");
    todayLabel = new QLabel(greetingBox);
    todayLabel->setProperty("role", "subtitle");
    greetingLayout->addWidget(greetingLabel);
    greetingLayout->addWidget(todayLabel);

    left->addWidget(greetingBox);

    // Hero call-to-action.
    auto *hero = new QFrame();
    hero->setProperty("card", true);
    auto *heroLayout = new QHBoxLayout(hero);
    heroLayout->setContentsMargins(20, 18, 20, 18);
    heroLayout->setSpacing(18);

    auto *heroText = new QVBoxLayout();
    heroText->setSpacing(3);
    auto *heroTitle = new QLabel(tr("Start a focus session"));
    heroTitle->setStyleSheet(
        QString("font-size:16px; font-weight:600; color:%1;")
            .arg(Theme::hex(Theme::textPrimary())));
    auto *heroSub = new QLabel(tr("Pick the apps to track, set a timer and dive in."));
    heroSub->setProperty("role", "subtitle");
    heroSub->setWordWrap(true);
    heroText->addWidget(heroTitle);
    heroText->addWidget(heroSub);
    heroLayout->addLayout(heroText, 1);

    auto *newSessionBtn = new QPushButton(tr("New Session"));
    newSessionBtn->setProperty("variant", "suggested");
    newSessionBtn->setCursor(Qt::PointingHandCursor);
    newSessionBtn->setMinimumHeight(36);
    connect(newSessionBtn, &QPushButton::clicked, this, [this]() { emit pageRequested(1); });

    auto *templatesBtn = new QPushButton(tr("Templates"));

    templatesBtn->setCursor(Qt::PointingHandCursor);
    templatesBtn->setMinimumHeight(36);
    connect(templatesBtn, &QPushButton::clicked, this, [this]() { emit pageRequested(3); });

    heroLayout->addWidget(newSessionBtn);
    heroLayout->addWidget(templatesBtn);

    left->addWidget(hero);

    // Recent sessions.
    auto *recentTitle = new QLabel(tr("Recent sessions"));
    recentTitle->setProperty("role", "section");
    left->addWidget(recentTitle);

    auto *recentContainer = new QWidget();
    recentLayout = new QVBoxLayout(recentContainer);
    recentLayout->setContentsMargins(0, 0, 0, 0);
    recentLayout->setSpacing(10);
    left->addWidget(recentContainer);

    left->addStretch();
    scroll->setWidget(leftWrap);
    outer->addWidget(scroll, 1);

    // ---- Week summary ------------------------------------------------------
    // Part of the single column (a fixed side column left too little room for
    // the cards and clipped them on 1200 px windows).
    auto *weekCard = new QFrame();
    weekCard->setProperty("card", true);
    auto *weekLayout = new QVBoxLayout(weekCard);
    weekLayout->setContentsMargins(18, 16, 18, 18);
    weekLayout->setSpacing(6);

    weekNav = new PeriodNavigator();
    connect(weekNav, &PeriodNavigator::changed, this, &DashboardPage::refreshStats);
    auto *weekHeader = new QHBoxLayout();
    weekHeader->addWidget(weekNav);
    weekHeader->addStretch();
    weekLayout->addLayout(weekHeader);
    weekLayout->addSpacing(4);

    weekFocusBig = new QLabel("0h 0m");
    weekFocusBig->setProperty("role", "metric");
    weekLayout->addWidget(weekFocusBig);

    weekFocusCaption = new QLabel(tr("focused so far"));
    weekFocusCaption->setProperty("role", "dim");
    weekLayout->addWidget(weekFocusCaption);

    chart = new WeeklyBarChart();
    chart->setFixedHeight(130);
    weekLayout->addWidget(chart);
    weekLayout->addSpacing(4);

    left->insertWidget(left->indexOf(recentTitle), weekCard);
}

void DashboardPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    loadWorkflows();
    refreshStats();
    buildRecentSessions();
}

void DashboardPage::loadWorkflows()
{
    const QString dir = AppPaths::workflowsDir();
    QDir d(dir);
    workflows.clear();
    if (!d.exists())
        return;

    templateCount = 0;
    const QStringList files = d.entryList(QStringList() << "*.json", QDir::Files);
    for (const QString &fileName : files) {
        try {
            Workflow wf = Workflow::loadWorkflowFromFile(d.filePath(fileName));
            if (wf.getIsFavorite())
                ++templateCount;          // templates are plans, not sessions
            else
                workflows.append(std::move(wf));
        } catch (const std::exception &e) {
            qWarning() << "[Dashboard] Failed to load workflow" << fileName << e.what();
        }
    }
    // Newest first ("yyyy-MM-dd HH:mm:ss" sorts chronologically as text).
    std::sort(workflows.begin(), workflows.end(), [](const Workflow &a, const Workflow &b) {
        return a.getDate() > b.getDate();
    });
}


void DashboardPage::refreshStats()
{
    const QDate today = QDate::currentDate();
    const QDate weekStart = weekNav->weekStart();
    const QDate weekEnd = weekNav->weekEnd();

    const int hour = QTime::currentTime().hour();
    const QString greeting = hour < 12 ? tr("Good morning")
                           : hour < 18 ? tr("Good afternoon")
                                       : tr("Good evening");
    greetingLabel->setText(greeting);
    todayLabel->setText(QLocale().toString(today, "dddd, d MMMM yyyy"));

    long weekMinutes = 0;
    long longest = 0;
    int weekSessions = 0;
    const int favorites = templateCount;
    QVector<double> minutesByDay(7, 0.0);

    for (const Workflow &wf : workflows) {
        const QDate d = QDateTime::fromString(QString::fromStdString(wf.getDate()),
                                              "yyyy-MM-dd HH:mm:ss").date();
        if (!d.isValid())
            continue;

        const int offset = weekStart.daysTo(d);
        if (offset >= 0 && offset < 7 && d <= weekEnd) {
            const long minutes = wf.sessionMinutes();
            weekMinutes += minutes;
            minutesByDay[offset] += minutes;
            longest = std::max(longest, minutes);
            ++weekSessions;
        }
    }

    // One line of supporting facts under the total, instead of a row of
    // big-number cards competing with it.
    QStringList facts;
    if (weekSessions > 0) {
        facts << tr("%n session(s)", nullptr, weekSessions);
        facts << tr("longest %1").arg(formatMinutes(longest));
    } else {
        facts << (weekNav->isCurrentWeek() ? tr("No focus sessions yet this week")
                                           : tr("No focus sessions that week"));
    }
    facts << tr("%n saved template(s)", nullptr, favorites);

    weekFocusBig->setText(formatMinutes(weekMinutes));
    weekFocusCaption->setText(facts.join("  ·  "));

    QStringList days;
    for (int i = 1; i <= 7; ++i)
        days << QLocale().dayName(i, QLocale::ShortFormat);
    chart->setData(days, minutesByDay, QCoreApplication::translate("Duration", "%1m"), weekNav->isCurrentWeek() ? today.dayOfWeek() - 1 : -1);
}

void DashboardPage::clearLayout(QLayout *layout)
{
    while (layout->count() > 0) {
        QLayoutItem *item = layout->takeAt(0);
        if (item->widget())
            item->widget()->deleteLater();
        delete item;
    }
}

void DashboardPage::buildRecentSessions()
{
    if (!recentLayout)
        return;

    clearLayout(recentLayout);

    if (workflows.isEmpty()) {
        auto *empty = new QFrame();
        empty->setProperty("card", true);
        auto *emptyLayout = new QVBoxLayout(empty);
        emptyLayout->setContentsMargins(24, 28, 24, 28);
        auto *emptyLabel = new QLabel(
            tr("No sessions yet. Start your first focus session to see it here."));
        emptyLabel->setAlignment(Qt::AlignCenter);
        emptyLabel->setProperty("role", "dim");
        emptyLayout->addWidget(emptyLabel);
        recentLayout->addWidget(empty);
        return;
    }

    const int maxRows = qMin(5, workflows.size());
    for (int i = 0; i < maxRows; ++i) {
        const Workflow &wf = workflows[i];
        const QString name = QString::fromStdString(wf.getName());

        auto *row = new QFrame();
        row->setProperty("card", true);
        row->setProperty("interactive", true);

        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(14, 12, 14, 12);
        rowLayout->setSpacing(14);

        // Session badge.
        auto *avatar = new QFrame();
        avatar->setFixedSize(40, 40);
        avatar->setStyleSheet(Theme::badgeFrameCss(12));
        auto *avatarLabel = new QLabel(avatar);
        avatarLabel->setAlignment(Qt::AlignCenter);
        const QString emoji = QString::fromStdString(wf.getIcon());
        const QString badge = emoji.isEmpty() ? name.left(1).toUpper() : emoji;
        avatarLabel->setText(badge);
        avatarLabel->setStyleSheet(Theme::badgeTextCss(badge, 20));
        auto *avatarLayout = new QVBoxLayout(avatar);
        avatarLayout->setContentsMargins(0, 0, 0, 0);
        avatarLayout->addWidget(avatarLabel);
        rowLayout->addWidget(avatar);

        // Name + meta.
        auto *textBox = new QVBoxLayout();
        textBox->setSpacing(3);
        auto *nameLabel = new QLabel(name);
        nameLabel->setStyleSheet(
            QString("font-size:14px; font-weight:600; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));

        const QDate d = QDateTime::fromString(QString::fromStdString(wf.getDate()),
                                              "yyyy-MM-dd HH:mm:ss").date();
        QString meta = d.isValid() ? QLocale().toString(d, "d MMM yyyy") : QString::fromStdString(wf.getDate());
        const auto &apps = wf.getApps();
        if (!apps.empty()) {
            meta += "  •  ";
            const size_t shown = std::min<size_t>(2, apps.size());
            for (size_t a = 0; a < shown; ++a) {
                meta += QString::fromStdString(apps[a]);
                if (a + 1 < shown)
                    meta += ", ";
            }
            if (apps.size() > shown)
                meta += QString(" +%1").arg(apps.size() - shown);
        }
        auto *metaLabel = new QLabel(meta);
        metaLabel->setProperty("role", "dim");
        textBox->addWidget(nameLabel);
        textBox->addWidget(metaLabel);
        rowLayout->addLayout(textBox, 1);

        auto *duration = new QLabel(formatMinutes(wf.sessionMinutes()));
        duration->setStyleSheet(
            QString("font-size:14px; font-weight:600; color:%1;")
                .arg(Theme::hex(Theme::textPrimary())));
        rowLayout->addWidget(duration);

        auto *reportBtn = new QPushButton(tr("Report"));
        reportBtn->setProperty("variant", "flat");
        reportBtn->setCursor(Qt::PointingHandCursor);
        const Workflow wfCopy = wf;
        connect(reportBtn, &QPushButton::clicked, this, [this, wfCopy]() {
            emit reportRequested(wfCopy);
        });
        rowLayout->addWidget(reportBtn);

        auto *startBtn = new QPushButton(tr("Start"));
        startBtn->setProperty("variant", "start");
        startBtn->setCursor(Qt::PointingHandCursor);
        connect(startBtn, &QPushButton::clicked, this, [this, wfCopy]() {
            activeWorkflow = std::make_unique<Workflow>(wfCopy);
            emit startWorkflowRequested(*activeWorkflow);
        });
        rowLayout->addWidget(startBtn);

        recentLayout->addWidget(row);
    }
}
