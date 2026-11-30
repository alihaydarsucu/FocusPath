#include "ResultPage.h"

#include "AppPaths.h"
#include "IconProvider.h"
#include "ProgressRing.h"
#include "ReportCharts.h"
#include "SummaryCard.h"
#include "Theme.h"
#include "Workflow.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace {

QFrame *card(QWidget *parent = nullptr)
{
    auto *c = new QFrame(parent);
    c->setProperty("card", true);
    return c;
}

QLabel *sectionTitle(const QString &text)
{
    auto *l = new QLabel(text);
    l->setProperty("role", "section");
    return l;
}

QWidget *legend()
{
    auto *w = new QWidget;
    auto *l = new QHBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(16);
    const struct { SessionSegment::Kind kind; const char *text; } items[] = {
        {SessionSegment::OnTask, QT_TRANSLATE_NOOP("ResultPage", "On task")},
        {SessionSegment::OffTask, QT_TRANSLATE_NOOP("ResultPage", "Off task")},
        {SessionSegment::Away, QT_TRANSLATE_NOOP("ResultPage", "Not used")},
    };
    for (const auto &it : items) {
        // Same rounded squares as the grid cells.
        auto *dot = new QLabel;
        dot->setFixedSize(12, 12);
        const QString fill = it.kind == SessionSegment::Away ? QString("rgba(0,0,0,0.05)")
                                                             : Theme::hex(ReportFormat::colorFor(it.kind));
        dot->setStyleSheet(QString("background:%1; border-radius:3px;").arg(fill));
        auto *t = new QLabel(QCoreApplication::translate("ResultPage", it.text));
        t->setProperty("role", "dim");
        l->addWidget(dot);
        l->addWidget(t);
    }
    l->addStretch();
    return w;
}

QString strong(const QString &text)
{
    return QString("<span style='color:%1; font-weight:600;'>%2</span>")
        .arg(Theme::hex(Theme::textPrimary()), text.toHtmlEscaped());
}

/// Two or three plain sentences that say what the numbers mean, so the
/// report reads before it is scanned.
QString storyFor(const SessionReport &report)
{
    QStringList s;
    const int rate = qRound(report.usage.listedPercent);
    s << QCoreApplication::translate("ResultPage", "You were on task for %1 of this %2 session.")
             .arg(strong(QCoreApplication::translate("Percent", "%1%").arg(rate)), strong(ReportFormat::duration(report.trackedMs)));

    if (report.attention.longestFocusMs >= 60000)
        s << QCoreApplication::translate("ResultPage", "Your longest unbroken stretch was %1.")
                 .arg(strong(ReportFormat::duration(report.attention.longestFocusMs)));

    // The app that took the most time away, and how often it did.
    const AppTotal *top = nullptr;
    for (const AppTotal &a : report.apps)
        if (!a.allowed && a.ms > 0 && (!top || a.ms > top->ms))
            top = &a;
    const int switches = report.attention.distractionCount;
    if (!top || switches == 0) {
        s << QCoreApplication::translate("ResultPage", "Nothing pulled you away for more than a few seconds.");
    } else {
        int visits = 0;
        for (const SessionSegment &seg : report.segments)
            if (seg.kind == SessionSegment::OffTask && seg.app == top->app && seg.ms >= 5000)
                ++visits;
        QString line = visits <= 1
                           ? QCoreApplication::translate("ResultPage", "%1 took the most time away: %2 in one stretch")
                                 .arg(strong(top->app), strong(ReportFormat::duration(top->ms)))
                           : QCoreApplication::translate("ResultPage", "%1 took the most time away: %2 over %3 visits")
                                 .arg(strong(top->app), strong(ReportFormat::duration(top->ms)))
                                 .arg(visits);
        if (switches > visits)
            line += QCoreApplication::translate("ResultPage", ", and you switched away %1 in total").arg(strong(
                        switches == 1 ? QCoreApplication::translate("ResultPage", "once") : QCoreApplication::translate("ResultPage", "%1 times").arg(switches)));
        s << line + ".";
    }

    if (report.awayMs >= 60000)
        s << QCoreApplication::translate("ResultPage", "You were away from the computer for %1.")
                 .arg(strong(ReportFormat::duration(report.awayMs)));
    return QString("<p style='line-height:150%;'>%1</p>").arg(s.join(" "));
}

} // namespace

ResultPage::ResultPage(QWidget *parent)
    : QWidget(parent)
{
    setupUI();
}

void ResultPage::setupUI()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *content = new QWidget;
    content->setObjectName("ReportContent");
    auto *layout = new QVBoxLayout(content);
    layout->setContentsMargins(28, 24, 28, 28);
    layout->setSpacing(16);

    // Header ------------------------------------------------------------
    auto *title = new QLabel(tr("Session report"));
    title->setProperty("role", "heading");
    workflowNameLabel = new QLabel("—");
    workflowNameLabel->setStyleSheet(QString("font-size:14px; font-weight:600; color:%1;")
                                         .arg(Theme::hex(Theme::textSecondary())));
    metaLabel = new QLabel;
    metaLabel->setProperty("role", "dim");
    auto *meta = new QHBoxLayout;
    meta->setSpacing(10);
    meta->addWidget(workflowNameLabel);
    meta->addWidget(metaLabel, 1);
    layout->addWidget(title);
    layout->addLayout(meta);

    bodyStack = new QStackedWidget;
    layout->addWidget(bodyStack, 1);

    // Report body ---------------------------------------------------------
    reportBody = new QWidget;
    auto *body = new QVBoxLayout(reportBody);
    body->setContentsMargins(0, 4, 0, 0);
    body->setSpacing(16);

    storyLabel = new QLabel;
    storyLabel->setWordWrap(true);
    storyLabel->setTextFormat(Qt::RichText);
    storyLabel->setMaximumWidth(760);
    storyLabel->setStyleSheet(QString("font-size:15px; color:%1;").arg(Theme::hex(Theme::textSecondary())));
    body->addWidget(storyLabel);

    // One summary panel: the focus-rate ring and the four numbers that
    // explain it, separated by a hairline instead of five separate cards.
    auto *summary = card();
    auto *top = new QHBoxLayout(summary);
    top->setContentsMargins(20, 18, 24, 18);
    top->setSpacing(24);

    auto *rl = new QVBoxLayout;
    rl->setSpacing(8);
    auto *ringTitle = sectionTitle(tr("Focus rate"));
    focusRing = new ProgressRing(summary);
    focusRing->setFixedSize(176, 176);
    focusRing->setColor(Theme::focus());
    rl->addWidget(ringTitle);
    rl->addWidget(focusRing, 1, Qt::AlignCenter);
    top->addLayout(rl);

    auto *divider = new QFrame(summary);
    divider->setFixedWidth(1);
    divider->setStyleSheet(QString("background:%1; border:none;").arg(Theme::hex(Theme::border())));
    top->addWidget(divider);

    auto *metrics = new QGridLayout;
    metrics->setHorizontalSpacing(24);
    metrics->setVerticalSpacing(12);
    focusCard = new SummaryCard(tr("Focused"), "—", tr("in allowed apps"), "appointment-new-symbolic");
    offTaskCard = new SummaryCard(tr("Off task"), "—", tr("in other apps"), "appointment-missed-symbolic");
    distractionCard = new SummaryCard(tr("Distractions"), "—", tr("switches away for 5 s or more"),
                                      "dialog-warning-symbolic");
    longestFocusCard = new SummaryCard(tr("Longest focus"), "—", tr("without leaving allowed apps"),
                                       "media-playback-start-symbolic");
    metrics->addWidget(focusCard, 0, 0);
    metrics->addWidget(offTaskCard, 0, 1);
    metrics->addWidget(distractionCard, 1, 0);
    metrics->addWidget(longestFocusCard, 1, 1);
    metrics->setColumnStretch(0, 1);
    metrics->setColumnStretch(1, 1);
    for (SummaryCard *c : {focusCard, offTaskCard, distractionCard, longestFocusCard})
        c->setFlat(true);
    top->addLayout(metrics, 1);
    body->addWidget(summary);

    auto *tlCard = card();
    auto *tl = new QVBoxLayout(tlCard);
    tl->setContentsMargins(18, 16, 18, 16);
    tl->setSpacing(14);
    tl->addWidget(sectionTitle(tr("Timeline")));
    timeline = new ActivityGrid(tlCard);
    tl->addWidget(timeline);
    tl->addWidget(legend());
    body->addWidget(tlCard);

    auto *appCard = card();
    auto *al = new QVBoxLayout(appCard);
    al->setContentsMargins(18, 16, 18, 16);
    al->setSpacing(10);
    al->addWidget(sectionTitle(tr("Time per app")));
    appBars = new AppUsageBars(appCard);
    al->addWidget(appBars);
    body->addWidget(appCard);

    auto *details = card();
    auto *dl = new QGridLayout(details);
    dl->setContentsMargins(18, 14, 18, 14);
    dl->setHorizontalSpacing(16);
    dl->setVerticalSpacing(8);
    dl->setColumnStretch(1, 1);
    auto *appsTitle = new QLabel(tr("Allowed apps"));
    appsTitle->setProperty("role", "dim");
    appsLabel = new QLabel("—");
    appsLabel->setWordWrap(true);
    auto *logTitle = new QLabel(tr("Log file"));
    logTitle->setProperty("role", "dim");
    logPathLabel = new QLabel("—");
    logPathLabel->setWordWrap(true);
    logPathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    dl->addWidget(appsTitle, 0, 0, Qt::AlignTop);
    dl->addWidget(appsLabel, 0, 1);
    dl->addWidget(logTitle, 1, 0, Qt::AlignTop);
    dl->addWidget(logPathLabel, 1, 1);
    body->addWidget(details);
    body->addStretch();
    bodyStack->addWidget(reportBody);

    // Empty state ---------------------------------------------------------
    auto *empty = card();
    auto *el = new QVBoxLayout(empty);
    el->setContentsMargins(24, 40, 24, 40);
    el->setSpacing(8);
    auto *emptyIcon = new QLabel;
    emptyIcon->setPixmap(IconProvider::tintedPixmap("document-open-recent-symbolic",
                                                    Theme::textMuted(), 32));
    emptyIcon->setAlignment(Qt::AlignCenter);
    auto *emptyTitle = new QLabel(tr("Nothing to report"));
    emptyTitle->setProperty("role", "section");
    emptyTitle->setAlignment(Qt::AlignCenter);
    emptyText = new QLabel;
    emptyText->setProperty("role", "dim");
    emptyText->setAlignment(Qt::AlignCenter);
    emptyText->setWordWrap(true);
    el->addWidget(emptyIcon);
    el->addWidget(emptyTitle);
    el->addWidget(emptyText);
    auto *emptyWrap = new QWidget;
    auto *ew = new QVBoxLayout(emptyWrap);
    ew->setContentsMargins(0, 4, 0, 0);
    ew->addWidget(empty);
    ew->addStretch();
    bodyStack->addWidget(emptyWrap);

    scroll->setWidget(content);
    root->addWidget(scroll, 1);

    // Footer ------------------------------------------------------------
    auto *footer = new QWidget(this);
    auto *fl = new QHBoxLayout(footer);
    fl->setContentsMargins(28, 12, 28, 18);
    saveBtn = new QPushButton(tr("Save image"));
    saveBtn->setIcon(IconProvider::tintedIcon("document-save-symbolic", Theme::textPrimary(), 16));
    saveBtn->setCursor(Qt::PointingHandCursor);
    connect(saveBtn, &QPushButton::clicked, this, &ResultPage::saveImage);
    auto *backBtn = new QPushButton(tr("Back to dashboard"));
    backBtn->setProperty("variant", "suggested");
    backBtn->setIcon(IconProvider::tintedIcon("go-previous-symbolic", QColor("#ffffff"), 16));
    backBtn->setCursor(Qt::PointingHandCursor);
    connect(backBtn, &QPushButton::clicked, this, &ResultPage::backRequested);
    fl->addWidget(saveBtn);
    fl->addStretch();
    fl->addWidget(backBtn);
    root->addWidget(footer);
}

void ResultPage::setWorkflowName(const QString &name)
{
    workflowNameLabel->setText(name);
}

void ResultPage::showReport(const Workflow &session, const SessionReport &report)
{
    workflowNameLabel->setText(QString::fromStdString(session.getName()));
    imageStamp = QString::fromStdString(session.fileStamp());

    const QDateTime started = QDateTime::fromString(QString::fromStdString(session.getDate()),
                                                    "yyyy-MM-dd HH:mm:ss");
    QStringList meta;
    if (started.isValid())
        meta << QLocale().toString(started, "d MMM yyyy, HH:mm");
    meta << tr("%1 planned").arg(ReportFormat::duration(qint64(session.getDuration()) * 60000));
    meta << tr("%1 tracked").arg(ReportFormat::duration(report.trackedMs));
    metaLabel->setText("·  " + meta.join("  ·  "));

    const double rate = report.usage.listedPercent;
    focusRing->setProgress(rate / 100.0);
    focusRing->setTimeText(QCoreApplication::translate("Percent", "%1%").arg(qRound(rate)));
    focusRing->setCaption(tr("on task"));

    focusCard->setValue(ReportFormat::duration(report.usage.listedTime));
    offTaskCard->setValue(ReportFormat::duration(report.usage.unlistedTime));
    distractionCard->setValue(QString::number(report.attention.distractionCount));
    longestFocusCard->setValue(ReportFormat::duration(report.attention.longestFocusMs));
    if (report.attention.longestDistractionMs > 0)
        offTaskCard->setCaption(tr("longest stretch %1")
                                    .arg(ReportFormat::duration(report.attention.longestDistractionMs)));
    else
        offTaskCard->setCaption(tr("in other apps"));

    timeline->setSegments(report.segments, started);
    storyLabel->setText(storyFor(report));
    appBars->setApps(report.apps);

    QStringList apps;
    for (const auto &a : session.getApps())
        apps << QString::fromStdString(a);
    appsLabel->setText(apps.join(", "));
    // Paths have no spaces; allow wrapping after each "/" so a long path
    // never forces the window wider than the screen.
    QString shownPath = report.logFile;
    if (shownPath.startsWith(QDir::homePath()))
        shownPath.replace(0, QDir::homePath().size(), "~");
    logPathLabel->setText(shownPath.replace('/', QStringLiteral("/\u200B")));
    logPathLabel->setToolTip(report.logFile);

    saveBtn->setEnabled(true);
    bodyStack->setCurrentWidget(reportBody);
}

void ResultPage::showMessage(const QString &message)
{
    metaLabel->clear();
    emptyText->setText(message);
    saveBtn->setEnabled(false);
    bodyStack->setCurrentIndex(1);
}

void ResultPage::saveImage()
{
    QWidget *content = findChild<QWidget *>("ReportContent");
    if (!content)
        return;
    const QString path = QString("%1/%2_report.png").arg(AppPaths::resultsDir(), imageStamp);
    const qreal dpr = devicePixelRatioF();
    QPixmap pix(content->size() * dpr);
    pix.setDevicePixelRatio(dpr);
    pix.fill(Theme::windowBg());
    content->render(&pix);
    if (pix.save(path))
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}
