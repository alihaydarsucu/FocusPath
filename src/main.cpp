#include "MainWindow.h"
#include "AppInfo.h"
#include "DesktopIntegration.h"
#include "Theme.h"
#include "IconProvider.h"
#include "Language.h"

#include <QApplication>

#include <functional>
#include <QIcon>
#include <QPointer>
#include <QStyleHints>
#include <QTimer>

#ifdef Q_OS_LINUX
#include <QDBusConnection>
#endif

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("FocusPath");
    QApplication::setOrganizationName("FocusPath");
    QApplication::setApplicationVersion(AppInfo::Version);
    // Matches the .desktop file name, so Wayland compositors show our icon
    // and group the window under the right launcher.
    QGuiApplication::setDesktopFileName(AppInfo::Id);
    QApplication::setWindowIcon(QIcon(":/icons/focuspath.svg"));

    DesktopIntegration::refreshIfMoved();

    // Apply the FocusPath design system (fonts + colors + saved light/dark mode).
    IconProvider::configure();
    Theme::apply(&a);

    Language::apply(Language::current());

    // Switching language or appearance rebuilds the window, so every page is
    // created again with the new translator and palette. The old window goes
    // first: it owns the focus tracker, and only one should run at a time.
    QPointer<MainWindow> window;
    std::function<void(int)> open;

    // System appearance: take over a changed desktop preference. If the window
    // is busy, it is picked up at the next rebuildPossible().
    const auto followSystem = [&] {
        if (Theme::mode() != Theme::Mode::System || Theme::systemPrefersDark() == Theme::isDark()
            || !window || !window->canRebuild())
            return;
        Theme::setMode(&a, Theme::Mode::System);
        open(window->onboardingStep());
    };
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    QObject::connect(a.styleHints(), &QStyleHints::colorSchemeChanged, &a, followSystem,
                     Qt::QueuedConnection);
#endif
#ifdef Q_OS_LINUX
    // Qt < 6.5 has no such signal, so listen to the desktop portal as well.
    // The timer also merges the repeated signals some portals send.
    QTimer systemChanged;
    systemChanged.setSingleShot(true);
    systemChanged.setInterval(50);
    QObject::connect(&systemChanged, &QTimer::timeout, &a, followSystem);
    QDBusConnection::sessionBus().connect(
        QString(), "/org/freedesktop/portal/desktop", "org.freedesktop.portal.Settings",
        "SettingChanged", {"org.freedesktop.appearance", "color-scheme"}, QString(),
        &systemChanged, SLOT(start()));
    // Right after login the portal may still be starting and miss the first question.
    QTimer::singleShot(3000, &a, followSystem);
#endif

    open = [&](int onboardingStep) {
        QRect geometry;
        bool maximized = false;
        if (window) {
            geometry = window->geometry();
            maximized = window->isMaximized();
            delete window;
        }
        window = new MainWindow(onboardingStep);
        window->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(window, &MainWindow::languageChangeRequested, &a,
                         [&](const QString &code, int step) {
                             Language::save(code);
                             Language::apply(code);
                             // Queued: the request comes from inside the old
                             // window's own event handler.
                             QTimer::singleShot(0, &a, [&, step] { open(step); });
                         });
        QObject::connect(window, &MainWindow::themeChangeRequested, &a,
                         [&](const QString &code) {
                             const Theme::Mode mode = Theme::modeFromCode(code);
                             Theme::saveMode(mode);
                             Theme::setMode(&a, mode);
                             QTimer::singleShot(0, &a, [&] { open(-1); });
                         });
        QObject::connect(window, &MainWindow::rebuildPossible, &a, followSystem,
                         Qt::QueuedConnection);
        if (geometry.isValid())
            window->setGeometry(geometry);
        if (maximized)
            window->showMaximized();
        else
            window->show();
    };
    open(-1);

    return a.exec();
}
