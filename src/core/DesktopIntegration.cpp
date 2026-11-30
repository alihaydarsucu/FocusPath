#include "DesktopIntegration.h"

#include <QCoreApplication>

#include "AppInfo.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTextStream>

namespace {

QString dataHome()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
}

QString desktopPath()
{
    return dataHome() + "/applications/" + QLatin1String(AppInfo::Id) + ".desktop";
}

QString iconPath()
{
    return dataHome() + "/icons/hicolor/scalable/apps/" + QLatin1String(AppInfo::Id) + ".svg";
}

QString appImagePath()
{
    return qEnvironmentVariable("APPIMAGE");
}

/// Desktop Entry spec: quote the path and escape the characters that are
/// special inside a quoted Exec argument.
QString quotedExec(QString path)
{
    for (const char *c : {"\\", "\"", "`", "$"})
        path.replace(QLatin1String(c), QLatin1String("\\") + QLatin1String(c));
    return "\"" + path + "\"";
}

void refreshMenus()
{
    // Optional helpers; GNOME also notices the new file on its own.
    QProcess::startDetached("update-desktop-database", {dataHome() + "/applications"});
    QProcess::startDetached("gtk-update-icon-cache", {"-q", "-t", dataHome() + "/icons/hicolor"});
}

} // namespace

bool DesktopIntegration::isAppImage()
{
    return !appImagePath().isEmpty();
}

bool DesktopIntegration::isInMenu()
{
    return QFile::exists(desktopPath());
}

QString DesktopIntegration::addToMenu()
{
    const QString appImage = appImagePath();
    if (appImage.isEmpty())
        return QCoreApplication::translate("DesktopIntegration", "FocusPath is not running from an AppImage.");

    if (!QDir().mkpath(QFileInfo(desktopPath()).path()) || !QDir().mkpath(QFileInfo(iconPath()).path()))
        return QCoreApplication::translate("DesktopIntegration", "Could not create %1").arg(dataHome());

    QFile::remove(iconPath());
    if (!QFile::copy(QStringLiteral(":/icons/focuspath.svg"), iconPath()))
        return QCoreApplication::translate("DesktopIntegration", "Could not write %1").arg(iconPath());
    QFile::setPermissions(iconPath(), QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup
                                          | QFile::ReadOther);

    QFile f(desktopPath());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return QCoreApplication::translate("DesktopIntegration", "Could not write %1").arg(desktopPath());
    QTextStream out(&f);
    out << "[Desktop Entry]\n"
           "Type=Application\n"
           "Name=FocusPath\n"
           "GenericName=Focus Tracker\n"
           "Comment=Track focus sessions and see where your attention went\n"
        << "Exec=" << quotedExec(appImage) << "\n"
        << "TryExec=" << appImage << "\n"
        << "Icon=" << AppInfo::Id << "\n"
        << "Terminal=false\n"
           "Categories=Utility;Office;\n"
           "Keywords=focus;productivity;pomodoro;timer;tracking;\n"
           "StartupNotify=true\n"
           "StartupWMClass=FocusPath\n"
           "X-FocusPath-AppImage=true\n";
    f.close();

    refreshMenus();
    return {};
}

void DesktopIntegration::removeFromMenu()
{
    QFile::remove(desktopPath());
    QFile::remove(iconPath());
    refreshMenus();
}

void DesktopIntegration::refreshIfMoved()
{
    const QString appImage = appImagePath();
    if (appImage.isEmpty() || !isInMenu())
        return;
    QFile f(desktopPath());
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    const QString content = QString::fromUtf8(f.readAll());
    f.close();
    // Only touch entries we wrote, and only when the path changed.
    if (!content.contains(QLatin1String("X-FocusPath-AppImage=true"))
        || content.contains("TryExec=" + appImage + "\n"))
        return;
    addToMenu();
}
