#include "WorkflowPage.h"

#include <QCoreApplication>

#include "AppInfo.h"
#include "ProgressRing.h"
#include "Theme.h"
#include "Workflow.h"

#ifdef Q_OS_LINUX
#include <QDBusConnection>
#include <QDBusMessage>
#else
#include <QApplication>
#include <QSystemTrayIcon>
#endif
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace {

QString clockText(qint64 ms)
{
    const qint64 s = qMax<qint64>(0, (ms + 999) / 1000);
    const qint64 h = s / 3600, m = (s % 3600) / 60, sec = s % 60;
    return h > 0 ? QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0'))
                 : QString("%1:%2").arg(m, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0'));
}

QString shortDuration(qint64 ms)
{
    const qint64 m = ms / 60000;
    if (m >= 60)
        return QCoreApplication::translate("Duration", "%1h %2m").arg(m / 60).arg(m % 60);
    if (m > 0)
        return QCoreApplication::translate("Duration", "%1m").arg(m);
    return QCoreApplication::translate("Duration", "%1s").arg(ms / 1000);
}

#ifdef Q_OS_LINUX
// Desktop notification through the freedesktop service (no extra dependency).
void notify(const QString &summary, const QString &body)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        "org.freedesktop.Notifications", "/org/freedesktop/Notifications",
        "org.freedesktop.Notifications", "Notify");
    msg << QStringLiteral("FocusPath") << uint(0) << QString::fromLatin1(AppInfo::Id) << summary << body
        << QStringList()
        << QVariantMap{{"urgency", QVariant::fromValue<uchar>(1)},
                       // Files it under FocusPath in the desktop's notification settings.
                       {"desktop-entry", QString::fromLatin1(AppInfo::Id)},
                       {"sound-name", QStringLiteral("complete")}}
        << int(-1);
    QDBusConnection::sessionBus().call(msg, QDBus::NoBlock);
}
#else
// Windows and macOS show notifications through a tray icon; it appears only
// for as long as the notification does.
void notify(const QString &summary, const QString &body)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;
    auto *tray = new QSystemTrayIcon(QApplication::windowIcon(), qApp);
    tray->show();
    tray->showMessage(summary, body, QSystemTrayIcon::Information, 10000);
    QTimer::singleShot(15000, tray, &QObject::deleteLater);
}
#endif

QFrame *statTile(const QString &caption, QLabel *&value, QWidget *parent)
{
    auto *tile = new QFrame(parent);
    tile->setProperty("card", true);
    auto *l = new QVBoxLayout(tile);
    l->setContentsMargins(18, 14, 18, 14);
    l->setSpacing(2);
    auto *cap = new QLabel(caption, tile);
    cap->setProperty("role", "dim");
    value = new QLabel("0s", tile);
    value->setProperty("role", "metric");
    l->addWidget(cap);
    l->addWidget(value);
    return tile;
}

} // namespace

WorkflowPage::WorkflowPage(QWidget *parent)
    : QWidget(parent)
{
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(40, 28, 40, 28);
    outer->setSpacing(20);

    // Session identity -------------------------------------------------
    auto *head = new QHBoxLayout;
    head->setSpacing(14);
    iconLabel = new QLabel(this);
    iconLabel->setFixedSize(52, 52);
    iconLabel->setAlignment(Qt::AlignCenter);
    iconLabel->setStyleSheet(QString("background:%1; border-radius:14px; font-family:%2; font-size:26px;")
                                 .arg(Theme::hex(Theme::accentSoft()), Theme::emojiFamilies()));
    auto *titles = new QVBoxLayout;
    titles->setSpacing(2);
    nameLabel = new QLabel(this);
    nameLabel->setProperty("role", "heading");
    appsLabel = new QLabel(this);
    appsLabel->setProperty("role", "subtitle");
    appsLabel->setWordWrap(true);
    titles->addWidget(nameLabel);
    titles->addWidget(appsLabel);
    head->addWidget(iconLabel, 0, Qt::AlignTop);
    head->addLayout(titles, 1);
    outer->addLayout(head);

    // Countdown ---------------------------------------------------------
    ring = new ProgressRing(this);
    ring->setMinimumSize(260, 260);
    outer->addWidget(ring, 1, Qt::AlignHCenter);

    // What is focused right now ----------------------------------------
    auto *statusCard = new QFrame(this);
    statusCard->setProperty("card", true);
    auto *sl = new QHBoxLayout(statusCard);
    sl->setContentsMargins(18, 14, 18, 14);
    sl->setSpacing(12);
    statusDot = new QLabel(statusCard);
    statusDot->setFixedSize(12, 12);
    auto *st = new QVBoxLayout;
    st->setSpacing(2);
    statusText = new QLabel(statusCard);
    statusText->setProperty("role", "section");
    statusDetail = new QLabel(statusCard);
    statusDetail->setProperty("role", "dim");
    statusDetail->setTextFormat(Qt::PlainText);
    st->addWidget(statusText);
    st->addWidget(statusDetail);
    sl->addWidget(statusDot, 0, Qt::AlignVCenter);
    sl->addLayout(st, 1);
    outer->addWidget(statusCard);

    // Live totals + stop ------------------------------------------------
    auto *bottom = new QHBoxLayout;
    bottom->setSpacing(12);
    bottom->addWidget(statTile(tr("Focused so far"), focusedValue, this), 1);
    bottom->addWidget(statTile(tr("Off task"), offTaskValue, this), 1);
    skipBtn = new QPushButton(tr("Skip break"), this);
    skipBtn->setMinimumHeight(44);
    skipBtn->setCursor(Qt::PointingHandCursor);
    skipBtn->setVisible(false);
    connect(skipBtn, &QPushButton::clicked, this, &WorkflowPage::skipBreak);
    bottom->addWidget(skipBtn, 0, Qt::AlignBottom);
    auto *stopBtn = new QPushButton(tr("End session"), this);
    stopBtn->setProperty("variant", "destructive");
    stopBtn->setMinimumHeight(44);
    stopBtn->setCursor(Qt::PointingHandCursor);
    connect(stopBtn, &QPushButton::clicked, this, &WorkflowPage::requestStop);
    bottom->addWidget(stopBtn, 0, Qt::AlignBottom);
    outer->addLayout(bottom);

    timer = new QTimer(this);
    timer->setInterval(500);
    connect(timer, &QTimer::timeout, this, &WorkflowPage::tick);
}

void WorkflowPage::setFocusProvider(std::function<FocusInfo()> provider)
{
    focusProvider = std::move(provider);
}

void WorkflowPage::start(const Workflow &workflow)
{
    const QString icon = QString::fromStdString(workflow.getIcon());
    iconLabel->setText(icon.isEmpty() ? QStringLiteral("🎯") : icon);
    nameLabel->setText(QString::fromStdString(workflow.getName()));
    QStringList apps;
    for (const std::string &a : workflow.getApps())
        apps << QString::fromStdString(a);
    appsLabel->setText(tr("Allowed: %1").arg(apps.join(" · ")));

    matcher = std::make_unique<AppMatcher>(workflow.getApps());
    pomodoro = workflow.getPomodoro();
    breakMinutes = workflow.getBreakMinutes();
    workMs = qint64(workflow.getDuration()) * 60 * 1000;
    workBlocksDone = 0;
    phase = Phase::Work;
    totalMs = workMs;
    focusedMs = offTaskMs = lastSampleMs = 0;
    running = true;
    clock.start();
    applyPhaseUi();
    tick();
    timer->start();
}

void WorkflowPage::tick()
{
    if (!running)
        return;
    const qint64 now = clock.elapsed();

    if (phase == Phase::Break) {
        const qint64 remaining = totalMs - now;
        ring->setTimeText(clockText(remaining));
        ring->setProgress(totalMs > 0 ? double(now) / double(totalMs) : 1.0);
        if (remaining <= 0) {
            notify(tr("Break over"), tr("Time to focus on %1 again").arg(nameLabel->text()));
            beginNextWork();
        }
        return;
    }

    const qint64 delta = now - lastSampleMs;
    lastSampleMs = now;

    const FocusInfo info = focusProvider ? focusProvider() : FocusInfo{};
    const bool away = info.isEmpty();
    // FocusPath's own window counts as neutral: looking at the timer is fine.
    const bool self = info.appName.compare("FocusPath", Qt::CaseInsensitive) == 0
                      || info.wmClass.compare("focuspath", Qt::CaseInsensitive) == 0;
    const bool onTask = !away && !self && matcher && matcher->matches(info);
    if (!away && !self)
        (onTask ? focusedMs : offTaskMs) += delta;
    updateFocusRow(info, onTask);

    focusedValue->setText(shortDuration(focusedMs));
    offTaskValue->setText(shortDuration(offTaskMs));

    const qint64 remaining = totalMs - now;
    ring->setTimeText(clockText(remaining));
    ring->setProgress(totalMs > 0 ? double(now) / double(totalMs) : 1.0);
    if (remaining <= 0) {
        if (pomodoro)
            finishWorkBlock();
        else
            finish(true);
    }
}

void WorkflowPage::finishWorkBlock()
{
    const qint64 elapsed = qMin(clock.elapsed(), totalMs);
    ++workBlocksDone;
    emit workBlockCompleted(elapsed / 1000);

    phase = Phase::Break;
    const bool longBreak = workBlocksDone % 4 == 0;
    totalMs = qint64(breakMinutes) * 60 * 1000 * (longBreak ? 3 : 1);
    clock.restart();
    lastSampleMs = 0;
    applyPhaseUi();
    notify(statusText->text(), statusDetail->text());
    ring->setTimeText(clockText(totalMs));
    ring->setProgress(0.0);
}

void WorkflowPage::beginNextWork()
{
    if (!running)
        return;
    phase = Phase::Work;
    totalMs = workMs;
    focusedMs = offTaskMs = lastSampleMs = 0;
    focusedValue->setText(shortDuration(0));
    offTaskValue->setText(shortDuration(0));
    // Direct connection: MainWindow starts the new block's log and tracking.
    emit nextBlockRequested();
    clock.restart();
    applyPhaseUi();
    tick();
}

void WorkflowPage::skipBreak()
{
    if (!running || phase != Phase::Break)
        return;
    beginNextWork();
}

void WorkflowPage::applyPhaseUi()
{
    const bool onBreak = phase == Phase::Break;
    skipBtn->setVisible(onBreak);
    if (onBreak) {
        const bool longBreak = totalMs > qint64(breakMinutes) * 60 * 1000;
        ring->setCaption(longBreak ? tr("Long break") : tr("Short break"));
        statusDot->setStyleSheet(QString("background:%1; border-radius:6px;")
                                     .arg(Theme::hex(Theme::accentText())));
        statusText->setText(tr("Break time"));
        statusDetail->setText(longBreak ? tr("Step away for a longer rest")
                                        : tr("Step away from the screen"));
    } else {
        ring->setCaption(tr("of %1").arg(shortDuration(workMs)));
    }
}

void WorkflowPage::updateFocusRow(const FocusInfo &info, bool onTask)
{
    QColor dot;
    QString text, detail;
    if (!focusProvider) {
        dot = Theme::textMuted();
        text = tr("Not tracking");
    } else if (info.isEmpty()) {
        dot = Theme::textMuted();
        text = tr("Away");
        detail = tr("No window is focused");
    } else {
        const QString app = !info.appName.isEmpty() ? info.appName : info.wmClass;
        const bool self = app.compare("FocusPath", Qt::CaseInsensitive) == 0;
        dot = self ? Theme::accentText() : onTask ? Theme::success() : Theme::warning();
        text = self ? QString("FocusPath") : onTask ? tr("On task · %1").arg(app)
                                                    : tr("Off task · %1").arg(app);
        detail = info.title;
    }
    statusDot->setStyleSheet(QString("background:%1; border-radius:6px;").arg(Theme::hex(dot)));
    statusText->setText(text);
    statusDetail->setText(statusDetail->fontMetrics().elidedText(detail, Qt::ElideRight,
                                                                  qMax(200, statusDetail->width())));
}

void WorkflowPage::requestStop()
{
    if (!running)
        return;
    QMessageBox box(this);
    box.setWindowTitle(tr("End session?"));
    if (pomodoro && phase == Phase::Break) {
        box.setText(tr("End the Pomodoro run now?"));
        box.setInformativeText(tr("The summary will include the blocks finished so far."));
    } else {
        box.setText(tr("End this focus session now?"));
        box.setInformativeText(tr("%1 left. The report will use the time tracked so far.")
                                   .arg(shortDuration(qMax<qint64>(0, totalMs - clock.elapsed()))));
    }
    box.setIcon(QMessageBox::Question);
    QPushButton *end = box.addButton(tr("End session"), QMessageBox::DestructiveRole);
    box.addButton(tr("Keep going"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() == end && running)
        finish(false);
}

void WorkflowPage::finish(bool completed)
{
    if (!running)
        return;
    running = false;
    timer->stop();
    if (phase == Phase::Break) {
        // Ending during a break: finished blocks are already saved.
        emit sessionFinished(0, false);
        return;
    }
    const qint64 elapsed = qMin(clock.elapsed(), totalMs);
    if (completed && !pomodoro)
        notify(tr("Focus session complete"),
               tr("%1 · %2 on task").arg(nameLabel->text(), shortDuration(focusedMs)));
    emit sessionFinished(elapsed / 1000, completed);
}
