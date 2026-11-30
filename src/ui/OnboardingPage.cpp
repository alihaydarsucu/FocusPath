#include "OnboardingPage.h"

#include "DesktopIntegration.h"
#include "IconProvider.h"
#include "SystemController.hpp"
#include "Theme.h"
#include "TrackerExtension.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {

constexpr int kColumnWidth = 560;

QLabel *heading(const QString &text)
{
    auto *l = new QLabel(text);
    l->setProperty("role", "heading");
    l->setWordWrap(true);
    return l;
}

QLabel *body(const QString &text)
{
    auto *l = new QLabel(text);
    l->setWordWrap(true);
    l->setTextFormat(Qt::RichText);
    l->setStyleSheet(QString("font-size:15px; color:%1;").arg(Theme::hex(Theme::textSecondary())));
    return l;
}

QLabel *note(const QString &text)
{
    auto *l = new QLabel(text);
    l->setWordWrap(true);
    l->setProperty("role", "dim");
    return l;
}

/// One line of status with a leading symbolic icon: green when done,
/// muted while something is still pending.
void setStatus(QLabel *label, bool ok, const QString &text)
{
    const QColor c = ok ? Theme::focusStrong() : Theme::textSecondary();
    const QString icon = ok ? "object-select-symbolic" : "dialog-information-symbolic";
    label->setText(QString("<span style='color:%1; font-weight:600;'>%2</span>")
                       .arg(Theme::hex(c), text.toHtmlEscaped()));
    if (auto *iconLabel = label->parentWidget()->findChild<QLabel *>(label->objectName() + "Icon"))
        iconLabel->setPixmap(IconProvider::tintedPixmap(icon, c, 16));
}

/// Status label with an icon label in front of it, wrapped in a row.
QWidget *statusRow(QLabel *&label, const QString &name)
{
    auto *row = new QWidget;
    auto *l = new QHBoxLayout(row);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(8);
    auto *icon = new QLabel(row);
    icon->setObjectName(name + "Icon");
    icon->setFixedSize(16, 16);
    label = new QLabel(row);
    label->setObjectName(name);
    label->setWordWrap(true);
    l->addWidget(icon, 0, Qt::AlignTop);
    l->addWidget(label, 1);
    return row;
}

} // namespace

bool OnboardingPage::isDone()
{
    return QSettings().value("onboarding/done", false).toBool();
}

void OnboardingPage::setDone(bool done)
{
    QSettings().setValue("onboarding/done", done);
}

OnboardingPage::OnboardingPage(SystemController *controller, QWidget *parent)
    : QWidget(parent), controller(controller)
{
    auto *outer = new QHBoxLayout(this);
    outer->setContentsMargins(28, 24, 28, 28);
    outer->addStretch();

    auto *column = new QWidget;
    column->setFixedWidth(kColumnWidth);
    auto *col = new QVBoxLayout(column);
    col->setContentsMargins(0, 0, 0, 0);
    col->setSpacing(0);
    col->addStretch(2);

    // Progress: "Step 2 of 4" with a row of short bars.
    auto *progress = new QHBoxLayout;
    progress->setSpacing(6);
    stepLabel = new QLabel;
    stepLabel->setProperty("role", "dim");
    progress->addWidget(stepLabel);
    progress->addSpacing(10);

    steps = new QStackedWidget;
    steps->addWidget(buildWelcome());
    steps->addWidget(buildTracking());
    if (DesktopIntegration::isAppImage())
        steps->addWidget(buildMenu());
    steps->addWidget(buildReady());

    for (int i = 0; i < steps->count(); ++i) {
        auto *dot = new QLabel;
        dot->setFixedSize(24, 4);
        dots << dot;
        progress->addWidget(dot);
    }
    progress->addStretch();
    col->addLayout(progress);
    col->addSpacing(24);
    col->addWidget(steps);
    col->addSpacing(28);

    auto *buttons = new QHBoxLayout;
    backBtn = new QPushButton("Back");
    backBtn->setProperty("variant", "flat");
    backBtn->setCursor(Qt::PointingHandCursor);
    nextBtn = new QPushButton("Continue");
    nextBtn->setProperty("variant", "suggested");
    nextBtn->setCursor(Qt::PointingHandCursor);
    nextBtn->setMinimumHeight(36);
    skipBtn = new QPushButton("Skip to dashboard");
    skipBtn->setProperty("variant", "flat");
    skipBtn->setCursor(Qt::PointingHandCursor);
    connect(skipBtn, &QPushButton::clicked, this, [this] {
        setDone(true);
        emit finished(false);
    });
    buttons->addWidget(backBtn);
    buttons->addStretch();
    buttons->addWidget(skipBtn);
    buttons->addWidget(nextBtn);
    col->addLayout(buttons);
    col->addStretch(3);

    outer->addWidget(column);
    outer->addStretch();

    connect(backBtn, &QPushButton::clicked, this, [this] { goTo(steps->currentIndex() - 1); });
    connect(nextBtn, &QPushButton::clicked, this, [this] { goTo(steps->currentIndex() + 1); });
    goTo(0);
}

QWidget *OnboardingPage::buildWelcome()
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);

    auto *logo = new QLabel;
    logo->setPixmap(QIcon(":/icons/focuspath.svg").pixmap(QSize(72, 72), devicePixelRatioF()));
    l->addWidget(logo);
    l->addSpacing(4);
    l->addWidget(heading("Welcome to FocusPath"));
    l->addWidget(body("FocusPath times a focus session and notes which app has focus while it "
                      "runs. Afterwards it shows how much of the session went to the apps you "
                      "meant to use, and what pulled you away."));
    l->addWidget(note("Everything stays on this computer. FocusPath records the name and window "
                      "title of the focused app, and only while a session is running."));
    l->addStretch();
    return w;
}

QWidget *OnboardingPage::buildTracking()
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);
    l->addWidget(heading("Let FocusPath see the focused app"));
    l->addWidget(statusRow(trackStatus, "trackStatus"));
    trackText = body(QString());
    l->addWidget(trackText);

    trackAction = new QPushButton("Install tracker");
    trackAction->setCursor(Qt::PointingHandCursor);
    trackAction->setMinimumHeight(36);
    connect(trackAction, &QPushButton::clicked, this, [this] {
        const QString error = TrackerExtension::install();
        if (!error.isEmpty()) {
            setStatus(trackStatus, false, "The tracker could not be installed");
            trackText->setText(error.toHtmlEscaped());
            return;
        }
        refreshTracking();
    });
    l->addWidget(trackAction, 0, Qt::AlignLeft);
    l->addStretch();
    return w;
}

QWidget *OnboardingPage::buildMenu()
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);
    l->addWidget(heading("Add FocusPath to your apps"));
    l->addWidget(body("FocusPath is running from an AppImage, so it isn't in your applications "
                      "menu yet. Add it to open FocusPath like any other app."));
    l->addWidget(statusRow(menuStatus, "menuStatus"));
    menuAction = new QPushButton("Add to applications menu");
    menuAction->setCursor(Qt::PointingHandCursor);
    menuAction->setMinimumHeight(36);
    connect(menuAction, &QPushButton::clicked, this, [this] {
        const QString error = DesktopIntegration::addToMenu();
        if (!error.isEmpty())
            setStatus(menuStatus, false, error);
        else
            refreshMenu();
    });
    l->addWidget(menuAction, 0, Qt::AlignLeft);
    l->addWidget(note("Keep the AppImage where it is; if you move it, FocusPath updates the menu "
                      "entry the next time you open it. You can remove the entry from About."));
    l->addStretch();
    return w;
}

QWidget *OnboardingPage::buildReady()
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);
    l->addWidget(heading("Your first session"));
    l->addWidget(body("A session needs two things: the apps you want to work in, and how long. "
                      "Anything else that takes focus counts as off task."));
    l->addWidget(note("Try a short one first, 10 minutes is enough, to see what the report "
                      "looks like."));
    l->addStretch();
    return w;
}

void OnboardingPage::restart()
{
    goTo(0);
}

void OnboardingPage::goTo(int index)
{
    if (index >= steps->count()) {
        setDone(true);
        emit finished(true);
        return;
    }
    index = qMax(0, index);
    steps->setCurrentIndex(index);

    const bool last = index == steps->count() - 1;
    stepLabel->setText(QString("Step %1 of %2").arg(index + 1).arg(steps->count()));
    for (int i = 0; i < dots.size(); ++i)
        dots[i]->setStyleSheet(QString("background:%1; border-radius:2px;")
                                   .arg(i <= index ? Theme::hex(Theme::accent())
                                                   : Theme::rgba(QColor(0, 0, 0), 0.10)));
    backBtn->setVisible(index > 0);

    skipBtn->setVisible(last);
    nextBtn->setText(last ? "Start first session" : index == 0 ? "Get started" : "Continue");
    Theme::setVariant(nextBtn, last ? "start" : "suggested");

    if (steps->currentWidget()->isAncestorOf(trackStatus))
        refreshTracking();
    if (menuStatus && steps->currentWidget()->isAncestorOf(menuStatus))
        refreshMenu();
}

void OnboardingPage::refreshTracking()
{
    const QString backend = controller->backendName();
    const bool ok = controller->trackingProblem().isEmpty();
    trackAction->hide();

    if (ok) {
        setStatus(trackStatus, true, backend == "gnome-shell" ? "Tracking works on GNOME Wayland"
                                                               : "Tracking works on this desktop");
        trackText->setText("Nothing to set up. FocusPath reads the focused window only while a "
                           "session is running.");
        return;
    }
    if (backend == "gnome-shell") {
        if (TrackerExtension::isInstalled()) {
            setStatus(trackStatus, false, "Log out and back in once");
            trackText->setText("The FocusPath Tracker extension is installed. GNOME loads new "
                               "extensions at login, so log out and back in before your first "
                               "session. You can finish this tour first.");
        } else {
            setStatus(trackStatus, false, "One step needed on GNOME Wayland");
            trackText->setText("Wayland keeps apps from seeing each other's windows, so FocusPath "
                               "uses a small GNOME Shell extension that reports only the focused "
                               "app and its window title to FocusPath, and nothing anywhere else. "
                               "After installing it, log out and back in once.");
            trackAction->show();
        }
        return;
    }
    setStatus(trackStatus, false, "This desktop isn't supported yet");
    trackText->setText("FocusPath can track windows on X11 sessions and on GNOME Wayland. Other "
                       "Wayland desktops don't let apps see the focused window yet. Logging in "
                       "to an X11 session works today.");
}

void OnboardingPage::refreshMenu()
{
    const bool in = DesktopIntegration::isInMenu();
    setStatus(menuStatus, in, in ? "FocusPath is in your applications menu" : "Not in the menu yet");
    menuAction->setVisible(!in);
}
