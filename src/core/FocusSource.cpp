#include "FocusSource.h"

#include "AppCatalog.h"

#if defined(Q_OS_WIN)
#include "WindowsFocusSource.h"
#elif defined(Q_OS_MACOS)
#include "MacFocusSource.h"
#else
#include "GnomeShellFocusSource.h"
#include "KWinFocusSource.h"
#include "WlrFocusSource.h"
#include "X11FocusSource.h"
#endif

#include <QByteArray>

std::unique_ptr<FocusSource> FocusSource::create()
{
#if defined(Q_OS_WIN)
    return std::make_unique<WindowsFocusSource>();
#elif defined(Q_OS_MACOS)
    return std::make_unique<MacFocusSource>();
#else
    const QByteArray forced = qgetenv("FOCUSPATH_BACKEND");
    const bool wayland = !qgetenv("WAYLAND_DISPLAY").isEmpty()
                         || qgetenv("XDG_SESSION_TYPE") == "wayland";
    const QByteArray desktop = qgetenv("XDG_CURRENT_DESKTOP").toLower();
    const bool gnome = desktop.contains("gnome");
    const bool kde = desktop.contains("kde");

    if (forced == "x11" || (!forced.size() && !wayland))
        return std::make_unique<X11FocusSource>();
    if (forced == "gnome-shell" || (!forced.size() && gnome))
        return std::make_unique<GnomeShellFocusSource>();
    if (forced == "kwin" || (!forced.size() && kde))
        return std::make_unique<KWinFocusSource>();
    // Every other Wayland desktop: ask the compositor through
    // wlr-foreign-toplevel-management. If it doesn't offer the protocol the
    // source reports itself unavailable with an explanation.
    return std::make_unique<WlrFocusSource>();
#endif
}

FocusInfo FocusSource::fromCompositor(const QString &appId, const QString &wmClass, const QString &title)
{
    FocusInfo info;
    info.wmClass = !wmClass.isEmpty() ? wmClass : appId;
    info.title = title;
    const AppCatalog &catalog = AppCatalog::instance();
    const AppEntry *entry = !appId.isEmpty() ? catalog.find(appId) : nullptr;
    if (!entry && !wmClass.isEmpty())
        entry = catalog.find(wmClass);
    if (entry) {
        info.appId = entry->id;
        info.appName = entry->name;
    } else {
        info.appName = info.wmClass;
    }
    return info;
}
