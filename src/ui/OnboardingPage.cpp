#include "OnboardingPage.h"

#include "DesktopIntegration.h"
#include "IconProvider.h"
#include "Language.h"
#include "SystemController.hpp"
#include "Theme.h"
#include "TrackerExtension.h"

#ifdef Q_OS_MACOS
#include "MacFocusSource.h"
#endif

#include <QButtonGroup>
#include <QFrame>
#include <QGuiApplication>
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
    const QColor c = ok ? Theme::focusText() : Theme::textSecondary();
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

/// A highlighted "collects no data" box with a lock icon.
QWidget *privacyRow(const QString &title, const QString &text)
{
    auto *box = new QFrame;
    box->setObjectName("PrivacyBox");
    box->setStyleSheet(QString("#PrivacyBox { background:%1; border-radius:10px; }")
                           .arg(Theme::isDark() ? Theme::rgba(Theme::focus(), 0.14)
                                                : Theme::rgba(Theme::focusStrong(), 0.08)));
    auto *l = new QHBoxLayout(box);
    l->setContentsMargins(14, 12, 14, 12);
    l->setSpacing(12);
    auto *icon = new QLabel;
    icon->setPixmap(IconProvider::tintedPixmap("security-high-symbolic", Theme::focusText(), 20));
    icon->setFixedSize(20, 20);
    l->addWidget(icon, 0, Qt::AlignTop);
    auto *texts = new QVBoxLayout;
    texts->setSpacing(2);
    auto *t = new QLabel(title);
    t->setStyleSheet(QString("font-weight:600; color:%1;").arg(Theme::hex(Theme::focusText())));
    auto *b = new QLabel(text);
    b->setWordWrap(true);
    b->setProperty("role", "dim");
    texts->addWidget(t);
    texts->addWidget(b);
    l->addLayout(texts, 1);
    return box;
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
    steps->addWidget(buildLanguage());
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
    backBtn = new QPushButton(tr("Back"));
    backBtn->setProperty("variant", "flat");
    backBtn->setCursor(Qt::PointingHandCursor);
    nextBtn = new QPushButton(tr("Continue"));
    nextBtn->setObjectName("onboardingNext");
    nextBtn->setProperty("variant", "suggested");
    nextBtn->setCursor(Qt::PointingHandCursor);
    nextBtn->setMinimumHeight(36);
    skipBtn = new QPushButton(tr("Skip to dashboard"));
    skipBtn->setObjectName("onboardingSkip");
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
    connect(nextBtn, &QPushButton::clicked, this, [this] {
        if (steps->currentIndex() == 0) {
            const QString code = languageGroup->checkedButton()->property("code").toString();
            Language::save(code);
            if (code != Language::applied()) {
                emit languageChosen(code, 1);
                return;
            }
        }
        goTo(steps->currentIndex() + 1);
    });
    goTo(0);
}

QWidget *OnboardingPage::buildLanguage()
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);

    auto *logo = new QLabel;
    logo->setPixmap(QIcon(":/icons/focuspath.svg").pixmap(QSize(72, 72), devicePixelRatioF()));
    l->addWidget(logo);
    l->addSpacing(4);
    // Asked before anything is translated, so it reads in both languages.
    l->addWidget(heading(QStringLiteral("Dil seçin \u00b7 Choose a language")));
    l->addWidget(note(QStringLiteral("Bunu daha sonra Hakkında penceresinden değiştirebilirsiniz.<br>"
                                     "You can change this later from About.")));
    l->addSpacing(6);

    languageGroup = new QButtonGroup(w);
    auto *row = new QHBoxLayout;
    row->setSpacing(12);
    const QString current = Language::current();
    for (const QString &code : Language::available()) {
        auto *b = new QPushButton(Language::nativeName(code));
        b->setProperty("code", code);
        b->setProperty("variant", "choice");
        b->setCheckable(true);
        b->setChecked(code == current);
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumHeight(56);
        languageGroup->addButton(b);
        row->addWidget(b, 1);
    }
    l->addLayout(row);
    l->addStretch();
    return w;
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
    l->addWidget(heading(tr("Welcome to FocusPath")));
    l->addWidget(body(tr("FocusPath times a focus session and notes which app has focus while it "
                      "runs. Afterwards it shows how much of the session went to the apps you "
                      "meant to use, and what pulled you away.")));
    l->addSpacing(4);
    l->addWidget(privacyRow(
        tr("FocusPath collects no data"),
        tr("It has no network access, accounts or analytics. It records the name and window "
           "title of the focused app only while a session runs, and keeps them on this "
           "computer.")));
    l->addStretch();
    return w;
}

QWidget *OnboardingPage::buildTracking()
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);
    l->addWidget(heading(tr("Let FocusPath see the focused app")));
    l->addWidget(statusRow(trackStatus, "trackStatus"));
    trackText = body(QString());
    l->addWidget(trackText);

    trackAction = new QPushButton(tr("Install tracker"));
    trackAction->setCursor(Qt::PointingHandCursor);
    trackAction->setMinimumHeight(36);
    connect(trackAction, &QPushButton::clicked, this, [this] {
#ifdef Q_OS_MACOS
        MacFocusSource::requestTitleAccess();
        return;
#endif
        const QString error = TrackerExtension::install();
        if (!error.isEmpty()) {
            setStatus(trackStatus, false, tr("The tracker could not be installed"));
            trackText->setText(error.toHtmlEscaped());
            return;
        }
        refreshTracking();
    });
    l->addWidget(trackAction, 0, Qt::AlignLeft);
    l->addStretch();
#ifdef Q_OS_MACOS
    // The permission is granted in System Settings; check again on return.
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState s) {
        if (s == Qt::ApplicationActive && steps->currentWidget()->isAncestorOf(trackStatus))
            refreshTracking();
    });
#endif
    return w;
}

QWidget *OnboardingPage::buildMenu()
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);
    l->addWidget(heading(tr("Add FocusPath to your apps")));
    l->addWidget(body(tr("FocusPath is running from an AppImage, so it isn't in your applications "
                      "menu yet. Add it to open FocusPath like any other app.")));
    l->addWidget(statusRow(menuStatus, "menuStatus"));
    menuAction = new QPushButton(tr("Add to applications menu"));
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
    l->addWidget(note(tr("Keep the AppImage where it is; if you move it, FocusPath updates the menu "
                      "entry the next time you open it. You can remove the entry from About.")));
    l->addStretch();
    return w;
}

QWidget *OnboardingPage::buildReady()
{
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(14);
    l->addWidget(heading(tr("Your first session")));
    l->addWidget(body(tr("A session needs two things: the apps you want to work in, and how long. "
                      "Anything else that takes focus counts as off task.")));
    l->addWidget(note(tr("Try a short one first, 10 minutes is enough, to see what the report "
                      "looks like.")));
    l->addStretch();
    return w;
}

int OnboardingPage::currentStep() const
{
    return steps->currentIndex();
}

void OnboardingPage::restart(int step)
{
    goTo(step);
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
    stepLabel->setText(QString(tr("Step %1 of %2")).arg(index + 1).arg(steps->count()));
    for (int i = 0; i < dots.size(); ++i)
        dots[i]->setStyleSheet(QString("background:%1; border-radius:2px;")
                                   .arg(i <= index ? Theme::hex(Theme::accentText())
                                                   : Theme::overlayRgba(0.10)));
    backBtn->setVisible(index > 0);

    skipBtn->setVisible(last);
    nextBtn->setText(last ? tr("Start first session") : index == 1 ? tr("Get started") : tr("Continue"));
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

#ifdef Q_OS_MACOS
    if (MacFocusSource::canReadTitles()) {
        setStatus(trackStatus, true, tr("Tracking works on macOS"));
        trackText->setText(tr("Nothing to set up. FocusPath reads the focused app and window "
                              "title only while a session is running."));
    } else {
        setStatus(trackStatus, true, tr("Tracking works on macOS, per app"));
        trackText->setText(tr("FocusPath already sees which app is in front. To record window "
                              "titles too, allow FocusPath under Privacy & Security > "
                              "Accessibility. It reads only the title of the focused window, "
                              "only while a session runs. This is optional."));
        trackAction->setText(tr("Open Accessibility settings"));
        trackAction->show();
    }
    return;
#endif

    if (ok) {
        setStatus(trackStatus, true, backend == "gnome-shell" ? tr("Tracking works on GNOME Wayland")
                                     : backend == "windows"   ? tr("Tracking works on Windows")
                                                              : tr("Tracking works on this desktop"));
        trackText->setText(tr("Nothing to set up. FocusPath reads the focused window only while a "
                           "session is running."));
        return;
    }
    if (backend == "gnome-shell") {
        if (TrackerExtension::isInstalled()) {
            setStatus(trackStatus, false, tr("Log out and back in once"));
            trackText->setText(tr("The FocusPath Tracker extension is installed. GNOME loads new "
                               "extensions at login, so log out and back in before your first "
                               "session. You can finish this tour first."));
        } else {
            setStatus(trackStatus, false, tr("One step needed on GNOME Wayland"));
            trackText->setText(tr("Wayland keeps apps from seeing each other's windows, so FocusPath "
                               "uses a small GNOME Shell extension that reports only the focused "
                               "app and its window title to FocusPath, and nothing anywhere else. "
                               "After installing it, log out and back in once."));
            trackAction->show();
        }
        return;
    }
    setStatus(trackStatus, false, tr("This desktop isn't supported yet"));
    trackText->setText(tr("FocusPath tracks windows on X11 sessions, on GNOME, on KDE Plasma and on "
                       "Wayland compositors such as Hyprland, Sway, niri, river, labwc and Wayfire. "
                       "This desktop doesn't tell other apps which window is focused; logging in "
                       "to an X11 session works today."));
}

void OnboardingPage::refreshMenu()
{
    const bool in = DesktopIntegration::isInMenu();
    setStatus(menuStatus, in, in ? tr("FocusPath is in your applications menu") : tr("Not in the menu yet"));
    menuAction->setVisible(!in);
}
