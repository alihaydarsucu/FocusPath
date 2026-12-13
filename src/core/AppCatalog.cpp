#include "AppCatalog.h"

#include "FocusSource.h"

#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
#include "PlatformApps.h"
#define FOCUSPATH_PLATFORM_APPS
#endif

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>
#include <QTextStream>

#include <algorithm>

#ifndef FOCUSPATH_PLATFORM_APPS
namespace {

struct RawEntry {
    QHash<QString, QString> keys;
};

// Minimal .desktop reader. QSettings' INI parser mangles values containing
// ';' or ',' (Categories, Keywords, OnlyShowIn), so parse by hand.
bool readDesktopEntry(const QString &path, RawEntry &out)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    QTextStream in(&f);
    bool inMain = false;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#'))
            continue;
        if (line.startsWith('[')) {
            if (inMain)
                break; // only [Desktop Entry] matters
            inMain = (line == QLatin1String("[Desktop Entry]"));
            continue;
        }
        if (!inMain)
            continue;
        const int eq = line.indexOf('=');
        if (eq > 0)
            out.keys.insert(line.left(eq).trimmed(), line.mid(eq + 1).trimmed());
    }
    return !out.keys.isEmpty();
}

QStringList applicationDirs()
{
    // XDG order: user dir first so local overrides win.
    QStringList dirs = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    const QString home = QDir::homePath();
    for (const QString &extra : {home + "/.local/share/flatpak/exports/share/applications",
                                 QStringLiteral("/var/lib/flatpak/exports/share/applications"),
                                 QStringLiteral("/var/lib/snapd/desktop/applications")}) {
        if (!dirs.contains(extra))
            dirs << extra;
    }
    return dirs;
}

QStringList currentDesktops()
{
    QStringList out;
    for (const QString &d : qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(':', Qt::SkipEmptyParts))
        out << d.toLower();
    return out;
}

bool shownOn(const QString &list, const QStringList &desktops, bool emptyMeans)
{
    const QStringList entries = list.split(';', Qt::SkipEmptyParts);
    if (entries.isEmpty())
        return emptyMeans;
    for (const QString &e : entries)
        if (desktops.contains(e.toLower()))
            return true;
    return false;
}

QString localizedName(const QHash<QString, QString> &k)
{
    const QLocale loc;
    const QString full = loc.name();                 // tr_TR
    const QString lang = full.section('_', 0, 0);    // tr
    for (const QString &key : {QString("Name[%1]").arg(full), QString("Name[%1]").arg(lang)})
        if (k.contains(key) && !k.value(key).isEmpty())
            return k.value(key);
    return k.value("Name");
}

QString execBase(const QString &exec)
{
    QString prog = exec.section(' ', 0, 0);
    if (prog == QLatin1String("env")) {
        // "env FOO=bar program %U"
        const QStringList parts = exec.split(' ', Qt::SkipEmptyParts);
        for (int i = 1; i < parts.size(); ++i)
            if (!parts[i].contains('=')) { prog = parts[i]; break; }
    }
    prog.remove('"');
    return QFileInfo(prog).fileName();
}

} // namespace
#endif

QString AppCatalog::normalize(QString value)
{
    value = value.trimmed().toLower();
    if (value.endsWith(QLatin1String(".desktop")))
        value.chop(8);
    return value;
}

const AppCatalog &AppCatalog::instance()
{
    static const AppCatalog catalog;
    return catalog;
}

AppCatalog::AppCatalog()
{
    scan();
}

void AppCatalog::add(const AppEntry &e, bool visible)
{
    const int index = m_all.size();
    m_all << e;
    // A desktop file's own id beats another file's Exec/WMClass alias
    // (foot.desktop vs foot-server.desktop, which runs "foot --server").
    if (!e.id.isEmpty())
        m_byKey.insert(normalize(e.id), index);
    for (const QString &alias : {e.wmClass, e.exec, e.name})
        if (!alias.isEmpty() && !m_byKey.contains(normalize(alias)))
            m_byKey.insert(normalize(alias), index);
    for (const QString &n : e.names)
        if (!m_byKey.contains(normalize(n)))
            m_byKey.insert(normalize(n), index);
    if (visible)
        m_apps << e;
}

void AppCatalog::scan()
{
#ifdef FOCUSPATH_PLATFORM_APPS
    for (const AppEntry &e : PlatformApps::scan())
        add(e, true);
#else
    const QStringList desktops = currentDesktops();
    QSet<QString> seenIds;

    for (const QString &dirPath : applicationDirs()) {
        QDir dir(dirPath);
        if (!dir.exists())
            continue;
        const QFileInfoList files = dir.entryInfoList({"*.desktop"}, QDir::Files);
        for (const QFileInfo &fi : files) {
            const QString id = fi.fileName();
            if (seenIds.contains(id))
                continue; // shadowed by a higher-priority dir
            seenIds.insert(id);

            RawEntry raw;
            if (!readDesktopEntry(fi.absoluteFilePath(), raw))
                continue;
            const auto &k = raw.keys;
            if (k.value("Type") != QLatin1String("Application") || k.value("Name").isEmpty())
                continue;

            AppEntry e;
            e.id = id;
            e.name = localizedName(k);
            for (auto it = k.cbegin(); it != k.cend(); ++it)
                if (it.key() == QLatin1String("Name") || it.key().startsWith(QLatin1String("Name[")))
                    e.names << it.value();
            e.icon = k.value("Icon");
            e.wmClass = k.value("StartupWMClass");
            e.exec = execBase(k.value("Exec"));
            e.dir = dir.absolutePath();

            const bool hidden = k.value("NoDisplay") == QLatin1String("true")
                                || k.value("Hidden") == QLatin1String("true");
            const bool desktopOk = shownOn(k.value("OnlyShowIn"), desktops, true)
                                   && !shownOn(k.value("NotShowIn"), desktops, false);
            add(e, !hidden && desktopOk);
        }
    }
#endif

    std::sort(m_apps.begin(), m_apps.end(), [](const AppEntry &a, const AppEntry &b) {
        return QString::localeAwareCompare(a.name, b.name) < 0;
    });
}

QSet<QString> AppCatalog::aliasesFor(const QString &nameOrId) const
{
    QSet<QString> out{normalize(nameOrId)};
    const auto it = m_byKey.constFind(normalize(nameOrId));
    if (it == m_byKey.cend())
        return out;
    const AppEntry &e = m_all.at(*it);
    for (const QString &alias : {e.id, e.wmClass, e.exec, e.name})
        if (!alias.isEmpty())
            out.insert(normalize(alias));
    for (const QString &n : e.names)
        out.insert(normalize(n));
    return out;
}

const AppEntry *AppCatalog::find(const QString &nameOrId) const
{
    const auto it = m_byKey.constFind(normalize(nameOrId));
    return it == m_byKey.cend() ? nullptr : &m_all.at(*it);
}

const AppEntry *AppCatalog::ownerOf(const QList<AppEntry> &apps, const QString &exePath)
{
    const QString path = QString(exePath).replace('\\', '/').toLower();
    // Windows' own tools share folders, and Steam games are apps of their own.
    if (path.contains(QLatin1String(":/windows/")) || path.contains(QLatin1String("/steamapps/")))
        return nullptr;

    const AppEntry *owner = nullptr;
    qsizetype best = 0;
    for (const AppEntry &app : apps) {
        const QString dir = app.dir.toLower() + '/';
        if (dir.size() < best || !path.startsWith(dir))
            continue;
        owner = dir.size() == best ? nullptr : &app;
        best = dir.size();
    }
    return owner;
}

QString AppCatalog::displayName(const QString &appId, const QString &wmClass) const
{
    for (const QString &key : {appId, wmClass}) {
        if (key.isEmpty())
            continue;
        const auto it = m_byKey.constFind(normalize(key));
        if (it != m_byKey.cend())
            return m_all.at(*it).name;
    }
    return !wmClass.isEmpty() ? wmClass : appId;
}

AppMatcher::AppMatcher(const std::vector<std::string> &allowedApps)
{
    const AppCatalog &catalog = AppCatalog::instance();
    for (const std::string &app : allowedApps)
        m_aliases.unite(catalog.aliasesFor(QString::fromStdString(app)));
    m_aliases.remove(QString());
}

bool AppMatcher::matches(const QString &appId, const QString &wmClass, const QString &appName) const
{
    for (const QString &v : {appId, wmClass, appName})
        if (!v.isEmpty() && m_aliases.contains(AppCatalog::normalize(v)))
            return true;
    return false;
}

bool AppMatcher::matches(const FocusInfo &info) const
{
    return matches(info.appId, info.wmClass, info.appName);
}
