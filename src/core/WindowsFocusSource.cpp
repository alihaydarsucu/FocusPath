#include "WindowsFocusSource.h"

#include "AppCatalog.h"

#include <QFileInfo>
#include <QHash>

#include <iterator>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <appmodel.h>

namespace {

struct ProcessInfo {
    QString exePath;
    QString description; // FileDescription from the version resource
};

QString exePathOf(DWORD pid)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return {};
    wchar_t buffer[MAX_PATH * 2];
    DWORD size = DWORD(std::size(buffer));
    QString path;
    if (QueryFullProcessImageNameW(process, 0, buffer, &size))
        path = QString::fromWCharArray(buffer, int(size));
    CloseHandle(process);
    return path;
}

/// "Microsoft.WindowsNotepad_8wekyb3d8bbwe!App"; empty for apps that don't
/// come as a package (Microsoft Store and built-in apps do).
QString packagedAppId(DWORD pid)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process)
        return {};
    wchar_t buffer[APPLICATION_USER_MODEL_ID_MAX_LENGTH + 1];
    UINT32 length = UINT32(std::size(buffer)); // includes the terminating null
    const LONG result = GetApplicationUserModelId(process, &length, buffer);
    CloseHandle(process);
    return result == ERROR_SUCCESS ? QString::fromWCharArray(buffer) : QString();
}

/// "Google Chrome" for chrome.exe: the name Explorer shows in Task Manager.
QString fileDescription(const QString &exePath)
{
    const std::wstring path = exePath.toStdWString();
    DWORD ignored = 0;
    const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &ignored);
    if (!size)
        return {};
    QByteArray data(int(size), Qt::Uninitialized);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data()))
        return {};

    struct Translation { WORD language; WORD codePage; } *translations = nullptr;
    UINT length = 0;
    if (!VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation",
                        reinterpret_cast<void **>(&translations), &length)
        || length < sizeof(Translation))
        return {};
    const QString key = QString("\\StringFileInfo\\%1%2\\FileDescription")
                            .arg(translations[0].language, 4, 16, QChar('0'))
                            .arg(translations[0].codePage, 4, 16, QChar('0'));
    wchar_t *value = nullptr;
    if (!VerQueryValueW(data.data(), key.toStdWString().c_str(),
                        reinterpret_cast<void **>(&value), &length)
        || !length)
        return {};
    return QString::fromWCharArray(value).trimmed();
}

const ProcessInfo &processInfo(DWORD pid)
{
    // Keyed by executable path, so a reused pid never keeps a stale name.
    static QHash<QString, ProcessInfo> cache;
    const QString path = exePathOf(pid);
    auto it = cache.find(path);
    if (it == cache.end())
        it = cache.insert(path, ProcessInfo{path, path.isEmpty() ? QString() : fileDescription(path)});
    return *it;
}

/// Store apps (Calculator, Settings, ...) run inside ApplicationFrameHost.exe;
/// the app's own process owns a child window of the frame.
struct FrameChildSearch { DWORD framePid; DWORD found; };

BOOL CALLBACK findAppChild(HWND child, LPARAM param)
{
    auto *search = reinterpret_cast<FrameChildSearch *>(param);
    DWORD pid = 0;
    GetWindowThreadProcessId(child, &pid);
    if (pid && pid != search->framePid) {
        search->found = pid;
        return FALSE;
    }
    return TRUE;
}

} // namespace

FocusInfo WindowsFocusSource::current()
{
    HWND window = GetForegroundWindow();
    if (!window)
        return {}; // lock screen, or the desktop switching
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (!pid)
        return {};

    ProcessInfo process = processInfo(pid);
    QString exe = QFileInfo(process.exePath).fileName().toLower();
    if (exe == QLatin1String("applicationframehost.exe")) {
        FrameChildSearch search{pid, 0};
        EnumChildWindows(window, findAppChild, reinterpret_cast<LPARAM>(&search));
        if (!search.found)
            return {}; // the app is still starting
        pid = search.found;
        process = processInfo(pid);
        exe = QFileInfo(process.exePath).fileName().toLower();
    }
    // The lock screen, Start menu and search are regular processes on Windows
    // 10 and 11. Like the overview on Linux, they are no app's window.
    for (const char *shell : {"lockapp.exe", "startmenuexperiencehost.exe", "searchhost.exe",
                              "shellexperiencehost.exe"})
        if (exe == QLatin1String(shell))
            return {};
    // Explorer also owns the desktop, the taskbar and the Alt+Tab switcher;
    // only its folder windows are the app.
    if (exe == QLatin1String("explorer.exe")) {
        wchar_t windowClass[64];
        const int length = GetClassNameW(window, windowClass, int(std::size(windowClass)));
        if (QString::fromWCharArray(windowClass, length) != QLatin1String("CabinetWClass"))
            return {};
    }

    wchar_t title[512];
    const int titleLength = GetWindowTextW(window, title, int(std::size(title)));

    FocusInfo info;
    info.appId = exe;                                  // "chrome.exe"
    info.wmClass = QFileInfo(exe).completeBaseName();  // "chrome"
    info.title = QString::fromWCharArray(title, titleLength);
    const AppCatalog &catalog = AppCatalog::instance();
    const AppEntry *app = catalog.find(packagedAppId(pid));
    if (app)
        info.appId = app->id;
    else
        app = catalog.find(info.appId);
    if (!app && (app = AppCatalog::ownerOf(catalog.apps(), process.exePath))) {
        info.appId = app->id;
        info.wmClass = app->wmClass;
    }
    info.appName = app ? app->name
                   : !process.description.isEmpty() ? process.description
                                                     : info.wmClass;
    return info;
}
