#pragma once

#include "FocusSource.h"

#include <QDBusContext>
#include <QObject>

class QDBusServiceWatcher;

// Reads the focused window on KDE Plasma (Wayland) from KWin itself.
//
// KWin does not offer wlr-foreign-toplevel-management, but it runs scripts
// on request: FocusPath loads a small KWin script over D-Bus for as long as
// it runs. The script calls Focus() on this object whenever the active
// window or its title changes, and is unloaded again on exit. Nothing is
// installed. Calls from anyone other than KWin are ignored.
class KWinFocusSource : public QObject, public FocusSource, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.alihaydarsucu.FocusPath.KWinTracker")

public:
    static constexpr const char *ObjectPath = "/io/github/alihaydarsucu/FocusPath/KWinTracker";
    static constexpr const char *PluginName = "focuspath-tracker";

    explicit KWinFocusSource(QObject *parent = nullptr);
    ~KWinFocusSource() override;

    FocusInfo current() override { return m_current; }
    Status status() const override { return m_loaded ? Status::Ok : Status::Unavailable; }
    QString problem() const override;
    QString name() const override { return QStringLiteral("kwin"); }

    /// The KWin script, with the receiving D-Bus name filled in.
    static QString script(const QString &service);

public slots:
    // Called by the KWin script.
    Q_SCRIPTABLE void Focus(const QString &desktopFileName, const QString &resourceClass,
                            const QString &caption);

private:
    void load();
    void unload();

    FocusInfo m_current;
    bool m_loaded = false;
    bool m_registered = false;
    QString m_scriptPath;
    QDBusServiceWatcher *m_watcher = nullptr;
};
