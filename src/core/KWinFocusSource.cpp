#include "KWinFocusSource.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

namespace {

constexpr const char *KWinService = "org.kde.KWin";
constexpr const char *ScriptingInterface = "org.kde.kwin.Scripting";

QDBusMessage scriptingCall(const QString &method)
{
    return QDBusMessage::createMethodCall(KWinService, QStringLiteral("/Scripting"),
                                          ScriptingInterface, method);
}

} // namespace

QString KWinFocusSource::script(const QString &service)
{
    // Works on Plasma 6 (windowActivated, activeWindow) and Plasma 5
    // (clientActivated, activeClient). Only the focused window's desktop file
    // name, class and title are sent, and only to FocusPath.
    QString js = QStringLiteral(R"JS(
const SERVICE = "%SERVICE%";
const PATH = "%PATH%";
const IFACE = "io.github.alihaydarsucu.FocusPath.KWinTracker";
const plasma6 = typeof workspace.windowActivated !== "undefined";
let current = null;

function report() {
    const w = current;
    callDBus(SERVICE, PATH, IFACE, "Focus",
             w ? String(w.desktopFileName || "") : "",
             w ? String(w.resourceClass || "") : "",
             w ? String(w.caption || "") : "");
}

function activated(w) {
    if (current) {
        try { current.captionChanged.disconnect(report); } catch (e) {}
    }
    current = w || null;
    if (current)
        current.captionChanged.connect(report);
    report();
}

if (plasma6)
    workspace.windowActivated.connect(activated);
else
    workspace.clientActivated.connect(activated);
activated(plasma6 ? workspace.activeWindow : workspace.activeClient);
)JS");
    js.replace(QLatin1String("%SERVICE%"), service);
    js.replace(QLatin1String("%PATH%"), QLatin1String(ObjectPath));
    return js;
}

KWinFocusSource::KWinFocusSource(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    m_registered = bus.registerObject(ObjectPath, this, QDBusConnection::ExportScriptableSlots);
    if (!m_registered)
        qWarning() << "[KWinFocusSource] Cannot register" << ObjectPath << bus.lastError().message();

    // Follow KWin being replaced (kwin_wayland --replace) instead of failing forever.
    m_watcher = new QDBusServiceWatcher(KWinService, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &newOwner) {
                m_loaded = false;
                m_current = {};
                if (!newOwner.isEmpty())
                    load();
            });

    load();
}

KWinFocusSource::~KWinFocusSource()
{
    unload();
    if (m_registered)
        QDBusConnection::sessionBus().unregisterObject(ObjectPath);
    if (!m_scriptPath.isEmpty())
        QFile::remove(m_scriptPath);
}

QString KWinFocusSource::problem() const
{
    if (m_loaded)
        return {};
    return QCoreApplication::translate("FocusSource", "FocusPath couldn't ask KWin which window is focused. "
        "Make sure KWin scripting is available, then restart FocusPath.");
}

void KWinFocusSource::load()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!m_registered || !bus.interface() || !bus.interface()->isServiceRegistered(KWinService).value()) {
        qWarning() << "[KWinFocusSource] KWin is not on the session bus";
        return;
    }

    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty())
        dir = QDir::tempPath();
    m_scriptPath = dir + QStringLiteral("/focuspath-kwin-tracker.js");
    QFile f(m_scriptPath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning() << "[KWinFocusSource] Cannot write" << m_scriptPath << f.errorString();
        return;
    }
    f.write(script(bus.baseService()).toUtf8());
    f.close();

    // A copy left behind by an earlier FocusPath that did not exit cleanly
    // would still report to that (gone) process; replace it.
    unload();

    QDBusMessage loadCall = scriptingCall(QStringLiteral("loadScript"));
    loadCall << m_scriptPath << QString::fromLatin1(PluginName);
    const QDBusReply<int> id = bus.call(loadCall, QDBus::Block, 2000);
    if (!id.isValid() || id.value() < 0) {
        qWarning() << "[KWinFocusSource] loadScript failed:"
                   << (id.isValid() ? QStringLiteral("id %1").arg(id.value()) : id.error().message());
        return;
    }

    // Plasma 6 exports loaded scripts at /Scripting/Script<id>, Plasma 5 at /<id>.
    for (const QString &path : {QStringLiteral("/Scripting/Script%1").arg(id.value()),
                                QStringLiteral("/%1").arg(id.value())}) {
        const QDBusMessage run = QDBusMessage::createMethodCall(KWinService, path, QStringLiteral("org.kde.kwin.Script"),
                                                                QStringLiteral("run"));
        const QDBusMessage reply = bus.call(run, QDBus::Block, 2000);
        if (reply.type() == QDBusMessage::ReplyMessage) {
            m_loaded = true;
            qInfo() << "[KWinFocusSource] KWin script running at" << path;
            return;
        }
    }
    qWarning() << "[KWinFocusSource] Could not start the KWin script";
    unload();
}

void KWinFocusSource::unload()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.interface() || !bus.interface()->isServiceRegistered(KWinService).value())
        return;
    QDBusMessage call = scriptingCall(QStringLiteral("unloadScript"));
    call << QString::fromLatin1(PluginName);
    bus.call(call, QDBus::Block, 2000);
}

void KWinFocusSource::Focus(const QString &desktopFileName, const QString &resourceClass,
                            const QString &caption)
{
    // Only KWin may tell us what is focused.
    if (calledFromDBus()) {
        const QDBusConnection bus = connection();
        const QString kwin = bus.interface() ? bus.interface()->serviceOwner(KWinService).value() : QString();
        if (message().service() != kwin)
            return;
    }
    m_current = (desktopFileName.isEmpty() && resourceClass.isEmpty() && caption.isEmpty())
                    ? FocusInfo{}
                    : fromCompositor(desktopFileName, resourceClass, caption);
}
