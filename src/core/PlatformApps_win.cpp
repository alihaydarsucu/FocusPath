#include "PlatformApps.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>

namespace {

QStringList startMenuDirs()
{
    QStringList dirs;
    for (const char *var : {"ProgramData", "APPDATA"}) {
        const QString base = qEnvironmentVariable(var);
        if (!base.isEmpty())
            dirs << QDir::fromNativeSeparators(base) + "/Microsoft/Windows/Start Menu/Programs";
    }
    return dirs;
}

/// Shortcuts to uninstallers, readmes and help files are not apps to focus in.
bool looksLikeApp(const QString &name, const QString &exe)
{
    const QString n = name.toLower();
    for (const char *skip : {"uninstall", "readme", "help", "documentation", "release notes"})
        if (n.contains(QLatin1String(skip)))
            return false;
    // "Windows Software Development Kit" and the like open a folder in Explorer.
    if (exe == QLatin1String("explorer.exe") && n != QLatin1String("file explorer"))
        return false;
    return !exe.startsWith(QLatin1String("unins"));
}

} // namespace

QList<AppEntry> PlatformApps::scan()
{
    QList<AppEntry> apps;
    QSet<QString> seen;
    for (const QString &dir : startMenuDirs()) {
        QDirIterator it(dir, {"*.lnk"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QFileInfo link(it.next());
            const QFileInfo target(link.symLinkTarget()); // Qt resolves .lnk on Windows
            if (target.suffix().compare(QLatin1String("exe"), Qt::CaseInsensitive) != 0)
                continue;
            QString program = target.completeBaseName();
            // Discord, Slack and other Squirrel apps all start through their own
            // Update.exe next to app-<version> folders; tell them apart by folder.
            if (program.compare(QLatin1String("update"), Qt::CaseInsensitive) == 0
                && !target.dir().entryList({"app-*"}, QDir::Dirs).isEmpty())
                program = target.dir().dirName();
            const QString exe = program.toLower() + QLatin1String(".exe");
            const QString name = link.completeBaseName();
            if (!looksLikeApp(name, exe) || seen.contains(exe))
                continue;
            seen.insert(exe);

            AppEntry e;
            e.id = exe;
            e.name = name;
            e.names = {name};
            e.exec = exe;
            e.wmClass = program;
            e.icon = link.absoluteFilePath();
            e.dir = target.absolutePath();
            apps << e;
        }
    }
    return apps;
}
