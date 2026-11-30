#include "MainWindow.h"
#include "AppInfo.h"
#include "DesktopIntegration.h"
#include "Theme.h"
#include "IconProvider.h"

#include <QApplication>
#include <QIcon>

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

    MainWindow w;
    w.show();

    return a.exec();
}
