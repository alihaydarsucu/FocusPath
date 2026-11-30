#pragma once

// Where FocusPath learns which application is focused.
//
//  * X11 sessions read _NET_ACTIVE_WINDOW directly (X11FocusSource).
//  * GNOME on Wayland hides other clients' windows from applications, so the
//    focused window comes from the bundled "FocusPath Tracker" GNOME Shell
//    extension over D-Bus (GnomeShellFocusSource).
//  * Windows asks for the foreground window and its process
//    (WindowsFocusSource).
//  * macOS asks NSWorkspace for the frontmost app; window titles need the
//    Accessibility permission (MacFocusSource).

#include <QString>
#include <memory>

struct FocusInfo {
    QString appId;    // desktop file id ("firefox-esr.desktop"), exe ("chrome.exe")
                      // or bundle id ("com.google.chrome")
    QString appName;  // human readable, e.g. "Firefox ESR"
    QString wmClass;  // X11 WM_CLASS / Wayland app id; exe or bundle executable name
    QString title;    // window title

    bool isEmpty() const { return appId.isEmpty() && wmClass.isEmpty() && title.isEmpty(); }
    bool sameWindowState(const FocusInfo &o) const
    {
        return appId == o.appId && wmClass == o.wmClass && title == o.title;
    }
};

class FocusSource {
public:
    enum class Status { Ok, Unavailable };

    virtual ~FocusSource() = default;

    /// Latest known focused window. Must be cheap: called on every tracker tick.
    virtual FocusInfo current() = 0;

    virtual Status status() const = 0;
    /// Short user-facing explanation when status() is Unavailable.
    virtual QString problem() const = 0;
    /// Backend name for logs and diagnostics ("x11", "gnome-shell", "windows",
    /// "macos").
    virtual QString name() const = 0;

    /// Picks the right backend for the running session.
    static std::unique_ptr<FocusSource> create();
};
