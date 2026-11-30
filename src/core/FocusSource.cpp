#include "FocusSource.h"

#include "GnomeShellFocusSource.h"
#include "WlrFocusSource.h"
#include "X11FocusSource.h"

#include <QByteArray>

std::unique_ptr<FocusSource> FocusSource::create()
{
    const QByteArray forced = qgetenv("FOCUSPATH_BACKEND");
    const bool wayland = !qgetenv("WAYLAND_DISPLAY").isEmpty()
                         || qgetenv("XDG_SESSION_TYPE") == "wayland";
    const bool gnome = qgetenv("XDG_CURRENT_DESKTOP").toLower().contains("gnome");

    if (forced == "x11" || (!forced.size() && !wayland))
        return std::make_unique<X11FocusSource>();
    if (forced == "gnome-shell" || (!forced.size() && gnome))
        return std::make_unique<GnomeShellFocusSource>();
    // Every other Wayland desktop: ask the compositor through
    // wlr-foreign-toplevel-management. If it doesn't offer the protocol the
    // source reports itself unavailable with an explanation.
    return std::make_unique<WlrFocusSource>();
}
