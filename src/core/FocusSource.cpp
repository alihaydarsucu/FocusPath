#include "FocusSource.h"

#include <QCoreApplication>

#if defined(Q_OS_WIN)
#include "WindowsFocusSource.h"
#elif defined(Q_OS_MACOS)
#include "MacFocusSource.h"
#else
#include "GnomeShellFocusSource.h"
#include "X11FocusSource.h"
#endif

#include <QByteArray>

namespace {

#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
// Used on Wayland desktops other than GNOME: there is no portable way to read
// the focused window there, so say so instead of logging nothing silently.
class UnsupportedFocusSource : public FocusSource {
public:
    FocusInfo current() override { return {}; }
    Status status() const override { return Status::Unavailable; }
    QString problem() const override
    {
        return QCoreApplication::translate("FocusSource", "Window tracking on this Wayland desktop is not supported yet. "
                              "Use GNOME (with the FocusPath Tracker extension) or an X11 session.");
    }
    QString name() const override { return QStringLiteral("unsupported"); }
};
#endif

} // namespace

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
    const bool gnome = qgetenv("XDG_CURRENT_DESKTOP").toLower().contains("gnome");

    if (forced == "x11" || (!forced.size() && !wayland))
        return std::make_unique<X11FocusSource>();
    if (forced == "gnome-shell" || gnome)
        return std::make_unique<GnomeShellFocusSource>();
    return std::make_unique<UnsupportedFocusSource>();
#endif
}
