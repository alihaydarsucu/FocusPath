#include "PlatformApps.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#include <wrl/client.h>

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

QString displayName(IShellItem *item, SIGDN kind)
{
    PWSTR text = nullptr;
    if (FAILED(item->GetDisplayName(kind, &text)))
        return {};
    const QString name = QString::fromWCharArray(text);
    CoTaskMemFree(text);
    return name;
}

/// Microsoft Store and built-in packaged apps (Notepad, Terminal, WhatsApp)
/// have no .lnk; the shell's Applications folder lists them by app user model
/// id, "Microsoft.WindowsNotepad_8wekyb3d8bbwe!App".
void addPackagedApps(QList<AppEntry> &apps)
{
    using Microsoft::WRL::ComPtr;
    ComPtr<IShellItem> folder;
    ComPtr<IEnumShellItems> items;
    if (FAILED(SHGetKnownFolderItem(FOLDERID_AppsFolder, KF_FLAG_DEFAULT, nullptr,
                                    IID_PPV_ARGS(&folder)))
        || FAILED(folder->BindToHandler(nullptr, BHID_EnumItems, IID_PPV_ARGS(&items))))
        return;
    ComPtr<IShellItem> item;
    while (items->Next(1, item.ReleaseAndGetAddressOf(), nullptr) == S_OK) {
        const QString aumid = displayName(item.Get(), SIGDN_PARENTRELATIVEPARSING);
        const QString name = displayName(item.Get(), SIGDN_NORMALDISPLAY);
        // The folder repeats the shortcuts too; only packaged apps have a "!".
        if (!aumid.contains('!') || name.isEmpty() || !looksLikeApp(name, QString()))
            continue;
        AppEntry e;
        e.id = aumid.toLower();
        e.name = name;
        e.names = {name};
        e.icon = QStringLiteral("shell:AppsFolder\\") + aumid;
        apps << e;
    }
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

    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    addPackagedApps(apps);
    if (SUCCEEDED(com))
        CoUninitialize();
    return apps;
}
