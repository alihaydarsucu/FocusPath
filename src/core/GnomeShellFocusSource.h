#pragma once

#include "FocusSource.h"

#include <QObject>

class QDBusServiceWatcher;

// Reads the focused window from the "FocusPath Tracker" GNOME Shell extension.
// The extension pushes FocusChanged signals, so current() never blocks on D-Bus:
// it returns the last value received.
class GnomeShellFocusSource : public QObject, public FocusSource {
    Q_OBJECT

public:
    static constexpr const char *Service   = "io.github.alihaydarsucu.FocusPath.Tracker";
    static constexpr const char *Path      = "/io/github/alihaydarsucu/FocusPath/Tracker";
    static constexpr const char *Interface = "io.github.alihaydarsucu.FocusPath.Tracker";

    explicit GnomeShellFocusSource(QObject *parent = nullptr);

    FocusInfo current() override { return m_current; }
    Status status() const override { return m_available ? Status::Ok : Status::Unavailable; }
    QString problem() const override;
    QString name() const override { return QStringLiteral("gnome-shell"); }

private slots:
    void onFocusChanged(const QString &appId, const QString &appName,
                        const QString &wmClass, const QString &title);

private:
    void refresh();

    FocusInfo m_current;
    bool m_available = false;
    QDBusServiceWatcher *m_watcher = nullptr;
};
