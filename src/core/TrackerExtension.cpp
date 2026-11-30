#include "TrackerExtension.h"

#include <QCoreApplication>

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>

namespace {

QString installDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
           + "/gnome-shell/extensions/" + QLatin1String(TrackerExtension::Uuid);
}

bool run(const QString &program, const QStringList &args, QString *out = nullptr)
{
    QProcess p;
    p.start(program, args);
    if (!p.waitForFinished(5000) || p.exitStatus() != QProcess::NormalExit || p.exitCode() != 0)
        return false;
    if (out)
        *out = QString::fromUtf8(p.readAllStandardOutput()).trimmed();
    return true;
}

} // namespace

bool TrackerExtension::isInstalled()
{
    return QFile::exists(installDir() + "/extension.js");
}

QString TrackerExtension::install()
{
    const QString dir = installDir();
    if (!QDir().mkpath(dir))
        return QCoreApplication::translate("TrackerExtension", "Could not create %1").arg(dir);

    for (const char *name : {"metadata.json", "extension.js"}) {
        const QString target = dir + "/" + QLatin1String(name);
        QFile::remove(target);
        if (!QFile::copy(QStringLiteral(":/gnome-shell-extension/") + QLatin1String(name), target))
            return QCoreApplication::translate("TrackerExtension", "Could not write %1").arg(target);
        QFile::setPermissions(target, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup
                                          | QFile::ReadOther);
    }

    // Works when GNOME Shell already knows the extension (re-install).
    if (run("gnome-extensions", {"enable", Uuid}))
        return {};

    // First install on Wayland: Shell hasn't scanned it yet, so add it to
    // the enabled list and it loads at the next login.
    QString current;
    if (!run("gsettings", {"get", "org.gnome.shell", "enabled-extensions"}, &current))
        return QCoreApplication::translate("TrackerExtension", "Installed, but could not enable it. Enable \"FocusPath Tracker\" "
                              "in the Extensions app after logging in again.");
    if (current.contains(QStringLiteral("'%1'").arg(Uuid)))
        return {};
    QString list = current;
    list.remove(QStringLiteral("@as "));
    list = list.trimmed();
    list = (list == QLatin1String("[]")) ? QStringLiteral("['%1']").arg(Uuid)
                                         : list.left(list.size() - 1) + QStringLiteral(", '%1']").arg(Uuid);
    if (!run("gsettings", {"set", "org.gnome.shell", "enabled-extensions", list}))
        return QCoreApplication::translate("TrackerExtension", "Installed, but could not enable it. Enable \"FocusPath Tracker\" "
                              "in the Extensions app after logging in again.");
    return {};
}
