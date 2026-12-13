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

    // Apply the FocusPath design system (fonts + global stylesheet).
    IconProvider::configure();
    Theme::apply(&a);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // The design is light only; keep the system title bar light with it.
    if (Theme::nativeFrame)
        a.styleHints()->setColorScheme(Qt::ColorScheme::Light);
#endif

    Language::apply(Language::current());

    // Switching language rebuilds the window, so every page is created again
    // with the new translator installed. The old window goes first: it owns
    // the focus tracker, and only one should run at a time.
    QPointer<MainWindow> window;
    std::function<void(int)> open = [&](int onboardingStep) {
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
