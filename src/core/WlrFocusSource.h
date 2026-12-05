#pragma once

#include "FocusSource.h"

#include <QHash>
#include <QObject>

struct wl_display;
struct wl_registry;
struct zwlr_foreign_toplevel_manager_v1;
struct zwlr_foreign_toplevel_handle_v1;
class QSocketNotifier;

// Reads the focused window through the wlr-foreign-toplevel-management
// Wayland protocol, which Hyprland, Sway, niri, river, labwc, Wayfire and
// other wlroots-style compositors offer to every client. It opens its own
// Wayland connection, so it works whether Qt itself runs on Wayland or on
// XWayland. The compositor pushes title/app id/state changes; current()
// only returns the cached focus.
class WlrFocusSource : public QObject, public FocusSource {
    Q_OBJECT

public:
    explicit WlrFocusSource(QObject *parent = nullptr);
    ~WlrFocusSource() override;

    FocusInfo current() override;
    Status status() const override { return m_manager ? Status::Ok : Status::Unavailable; }
    QString problem() const override;
    QString name() const override { return QStringLiteral("wlr"); }

    /// True when the running Wayland compositor offers the protocol.
    bool isSupported() const { return m_manager != nullptr; }

    struct Toplevel {
        QString title, appId;
        QString pendingTitle, pendingAppId;
        bool hasPendingTitle = false, hasPendingAppId = false;
        bool activated = false;
        bool pendingActivated = false;
    };

    // Called from the C listeners.
    void onGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version);
    void onToplevel(zwlr_foreign_toplevel_handle_v1 *handle);
    void onDone(zwlr_foreign_toplevel_handle_v1 *handle);
    void onClosed(zwlr_foreign_toplevel_handle_v1 *handle);
    void onFinished();
    Toplevel *toplevel(zwlr_foreign_toplevel_handle_v1 *handle);

private:
    void dispatch();
    void closeConnection();

    wl_display *m_display = nullptr;
    wl_registry *m_registry = nullptr;
    zwlr_foreign_toplevel_manager_v1 *m_manager = nullptr;
    QSocketNotifier *m_notifier = nullptr;
    QHash<zwlr_foreign_toplevel_handle_v1 *, Toplevel> m_toplevels;
    zwlr_foreign_toplevel_handle_v1 *m_focused = nullptr;
    bool m_waylandSession = false;
};
