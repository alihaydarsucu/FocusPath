#include "WlrFocusSource.h"

#include "AppCatalog.h"

#include <QCoreApplication>
#include <QDebug>
#include <QSocketNotifier>

#include <wayland-client.h>

#include "wlr-foreign-toplevel-management-unstable-v1-client-protocol.h"

namespace {

WlrFocusSource *self(void *data) { return static_cast<WlrFocusSource *>(data); }

// ---- zwlr_foreign_toplevel_handle_v1 ----

void handleTitle(void *data, zwlr_foreign_toplevel_handle_v1 *h, const char *title)
{
    if (auto *t = self(data)->toplevel(h))
    {
        t->pendingTitle = QString::fromUtf8(title);
        t->hasPendingTitle = true;
    }
}

void handleAppId(void *data, zwlr_foreign_toplevel_handle_v1 *h, const char *appId)
{
    if (auto *t = self(data)->toplevel(h))
    {
        t->pendingAppId = QString::fromUtf8(appId);
        t->hasPendingAppId = true;
    }
}

void handleOutputEnter(void *, zwlr_foreign_toplevel_handle_v1 *, wl_output *) {}
void handleOutputLeave(void *, zwlr_foreign_toplevel_handle_v1 *, wl_output *) {}

void handleState(void *data, zwlr_foreign_toplevel_handle_v1 *h, wl_array *state)
{
    auto *t = self(data)->toplevel(h);
    if (!t)
        return;
    t->pendingActivated = false;
    const auto *it = static_cast<const uint32_t *>(state->data);
    const size_t count = state->size / sizeof(uint32_t);
    for (size_t i = 0; i < count; ++i)
        if (it[i] == ZWLR_FOREIGN_TOPLEVEL_HANDLE_V1_STATE_ACTIVATED)
            t->pendingActivated = true;
}

void handleDone(void *data, zwlr_foreign_toplevel_handle_v1 *h) { self(data)->onDone(h); }
void handleClosed(void *data, zwlr_foreign_toplevel_handle_v1 *h) { self(data)->onClosed(h); }
void handleParent(void *, zwlr_foreign_toplevel_handle_v1 *, zwlr_foreign_toplevel_handle_v1 *) {}

const zwlr_foreign_toplevel_handle_v1_listener handleListener = {
    handleTitle,  handleAppId, handleOutputEnter, handleOutputLeave,
    handleState,  handleDone,  handleClosed,      handleParent,
};

// ---- zwlr_foreign_toplevel_manager_v1 ----

void managerToplevel(void *data, zwlr_foreign_toplevel_manager_v1 *, zwlr_foreign_toplevel_handle_v1 *h)
{
    self(data)->onToplevel(h);
}

void managerFinished(void *data, zwlr_foreign_toplevel_manager_v1 *) { self(data)->onFinished(); }

const zwlr_foreign_toplevel_manager_v1_listener managerListener = {managerToplevel, managerFinished};

// ---- wl_registry ----

void registryGlobal(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version)
{
    self(data)->onGlobal(registry, name, interface, version);
}

void registryGlobalRemove(void *, wl_registry *, uint32_t) {}

const wl_registry_listener registryListener = {registryGlobal, registryGlobalRemove};

} // namespace

WlrFocusSource::WlrFocusSource(QObject *parent)
    : QObject(parent)
{
    m_waylandSession = !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY");
    m_display = wl_display_connect(nullptr);
    if (!m_display) {
        qWarning() << "[WlrFocusSource] Cannot connect to the Wayland display";
        return;
    }
    m_registry = wl_display_get_registry(m_display);
    wl_registry_add_listener(m_registry, &registryListener, this);
    // First round trip: globals (binds the manager). Second: the manager's
    // initial toplevel list and each toplevel's title/app id/state.
    wl_display_roundtrip(m_display);
    if (!m_manager) {
        qWarning() << "[WlrFocusSource] Compositor does not offer zwlr_foreign_toplevel_manager_v1";
        closeConnection();
        return;
    }
    wl_display_roundtrip(m_display);

    m_notifier = new QSocketNotifier(wl_display_get_fd(m_display), QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &WlrFocusSource::dispatch);
}

WlrFocusSource::~WlrFocusSource()
{
    closeConnection();
}

void WlrFocusSource::closeConnection()
{
    delete m_notifier;
    m_notifier = nullptr;
    for (auto it = m_toplevels.cbegin(); it != m_toplevels.cend(); ++it)
        zwlr_foreign_toplevel_handle_v1_destroy(it.key());
    m_toplevels.clear();
    m_focused = nullptr;
    if (m_manager) {
        zwlr_foreign_toplevel_manager_v1_destroy(m_manager);
        m_manager = nullptr;
    }
    if (m_registry) {
        wl_registry_destroy(m_registry);
        m_registry = nullptr;
    }
    if (m_display) {
        wl_display_disconnect(m_display);
        m_display = nullptr;
    }
}

QString WlrFocusSource::problem() const
{
    if (m_manager)
        return {};
    if (!m_waylandSession)
        return QCoreApplication::translate("FocusSource", "Could not connect to the Wayland display.");
    return QCoreApplication::translate("FocusSource", "This Wayland desktop doesn't tell other apps which window is "
        "focused. FocusPath works on GNOME, on X11 sessions and on compositors that support "
        "wlr-foreign-toplevel-management, such as Hyprland, Sway, niri, river, labwc and Wayfire.");
}

void WlrFocusSource::dispatch()
{
    if (!m_display)
        return;
    if (wl_display_dispatch(m_display) < 0) {
        qWarning() << "[WlrFocusSource] Lost the Wayland connection";
        closeConnection();
        return;
    }
    // Destroy requests sent from the listeners.
    wl_display_flush(m_display);
}

FocusInfo WlrFocusSource::current()
{
    FocusInfo info;
    const auto it = m_toplevels.constFind(m_focused);
    if (it == m_toplevels.cend())
        return info;

    // Wayland app ids are usually the desktop file id without ".desktop"
    // ("org.gnome.Nautilus", "firefox"); some apps use their old WM class.
    info.wmClass = it->appId;
    info.title = it->title;
    if (const AppEntry *entry = AppCatalog::instance().find(it->appId)) {
        info.appId = entry->id;
        info.appName = entry->name;
    } else {
        info.appName = it->appId;
    }
    return info;
}

void WlrFocusSource::onGlobal(wl_registry *registry, uint32_t name, const char *interface, uint32_t version)
{
    if (m_manager || qstrcmp(interface, zwlr_foreign_toplevel_manager_v1_interface.name) != 0)
        return;
    const uint32_t v = qMin<uint32_t>(version, 3);
    m_manager = static_cast<zwlr_foreign_toplevel_manager_v1 *>(
        wl_registry_bind(registry, name, &zwlr_foreign_toplevel_manager_v1_interface, v));
    zwlr_foreign_toplevel_manager_v1_add_listener(m_manager, &managerListener, this);
}

void WlrFocusSource::onToplevel(zwlr_foreign_toplevel_handle_v1 *handle)
{
    m_toplevels.insert(handle, Toplevel{});
    zwlr_foreign_toplevel_handle_v1_add_listener(handle, &handleListener, this);
}

WlrFocusSource::Toplevel *WlrFocusSource::toplevel(zwlr_foreign_toplevel_handle_v1 *handle)
{
    const auto it = m_toplevels.find(handle);
    return it == m_toplevels.end() ? nullptr : &it.value();
}

void WlrFocusSource::onDone(zwlr_foreign_toplevel_handle_v1 *handle)
{
    Toplevel *t = toplevel(handle);
    if (!t)
        return;
    // Title and app id are only sent when they change, state on every update.
    if (t->hasPendingTitle)
        t->title = t->pendingTitle;
    if (t->hasPendingAppId)
        t->appId = t->pendingAppId;
    t->hasPendingTitle = t->hasPendingAppId = false;
    t->activated = t->pendingActivated;

    if (t->activated)
        m_focused = handle;
    else if (m_focused == handle)
        m_focused = nullptr; // nothing focused (desktop, lock screen) until another window says so
}

void WlrFocusSource::onClosed(zwlr_foreign_toplevel_handle_v1 *handle)
{
    if (m_focused == handle)
        m_focused = nullptr;
    m_toplevels.remove(handle);
    zwlr_foreign_toplevel_handle_v1_destroy(handle);
}

void WlrFocusSource::onFinished()
{
    // The compositor stopped sending toplevels (for example it is shutting down).
    for (auto it = m_toplevels.cbegin(); it != m_toplevels.cend(); ++it)
        zwlr_foreign_toplevel_handle_v1_destroy(it.key());
    m_toplevels.clear();
    m_focused = nullptr;
    zwlr_foreign_toplevel_manager_v1_destroy(m_manager);
    m_manager = nullptr;
}
