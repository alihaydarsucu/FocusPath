#include "GnomeShellFocusSource.h"

#include <QCoreApplication>

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDebug>

GnomeShellFocusSource::GnomeShellFocusSource(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();

    bus.connect(Service, Path, Interface, QStringLiteral("FocusChanged"), this,
                SLOT(onFocusChanged(QString, QString, QString, QString)));

    // The extension can be enabled/disabled (or GNOME Shell restarted) while
    // FocusPath runs; follow it instead of failing forever.
    m_watcher = new QDBusServiceWatcher(Service, bus,
                                        QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &newOwner) {
                m_available = !newOwner.isEmpty();
                if (m_available)
                    refresh();
                else
                    m_current = {};
            });

    m_available = bus.interface() && bus.interface()->isServiceRegistered(Service).value();
    if (m_available)
        refresh();
}

QString GnomeShellFocusSource::problem() const
{
    if (m_available)
        return {};
    return QCoreApplication::translate("FocusSource", "FocusPath can't see other windows on Wayland without its GNOME Shell "
        "extension. Run extras/gnome-shell/install.sh, then log out and back in.");
}

void GnomeShellFocusSource::refresh()
{
    QDBusMessage call = QDBusMessage::createMethodCall(Service, Path, Interface,
                                                       QStringLiteral("GetFocus"));
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(call, 1000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher *w) {
                QDBusPendingReply<QString, QString, QString, QString> reply = *w;
                if (reply.isValid())
                    onFocusChanged(reply.argumentAt<0>(), reply.argumentAt<1>(),
                                   reply.argumentAt<2>(), reply.argumentAt<3>());
                else
                    qWarning() << "[GnomeShellFocusSource] GetFocus failed:" << reply.error().message();
                w->deleteLater();
            });
}

void GnomeShellFocusSource::onFocusChanged(const QString &appId, const QString &appName,
                                           const QString &wmClass, const QString &title)
{
    m_available = true;
    m_current = {appId, appName, wmClass, title};
}
