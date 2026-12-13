#pragma once

// Installed applications, read from .desktop entries on Linux (PlatformApps
// on Windows and macOS), and matching between what a session allows
// ("Firefox ESR") and what the tracker sees (app id "firefox-esr.desktop",
// WM class "firefox-esr").

#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

#include <string>
#include <vector>

struct FocusInfo;

struct AppEntry {
    QString id;          // desktop file id, e.g. "org.gnome.Ptyxis.desktop"
    QString name;        // localized display name
    QStringList names;   // every Name / Name[xx] variant (for matching old data)
    QString icon;        // Icon= value (theme name or absolute path); on Windows
                         // and macOS the shortcut, shell item or bundle path
    QString wmClass;     // StartupWMClass=
    QString exec;        // basename of the Exec= program
    QString dir;         // directory the entry came from (for relative icons);
                         // on Windows the folder of the .exe
};

class AppCatalog {
public:
    /// Shared, lazily scanned catalog.
    static const AppCatalog &instance();

    /// Launchable apps a user would pick: no NoDisplay/Hidden entries and
    /// nothing restricted to other desktops. Sorted by name.
    const QList<AppEntry> &apps() const { return m_apps; }

    /// Every lowercase identifier the tracker might report for the app the
    /// user picked by this name (or desktop id). Always contains the name.
    QSet<QString> aliasesFor(const QString &nameOrId) const;

    /// Entry for a display name, desktop id, WM class or exec name; null if unknown.
    const AppEntry *find(const QString &nameOrId) const;

    /// Display name for a tracker identity, falling back to the raw value.
    QString displayName(const QString &appId, const QString &wmClass) const;

    /// The app installed in the closest folder above an executable no entry
    /// names itself: Steam draws its window from
    /// Steam/bin/cef/.../steamwebhelper.exe, Discord from Discord/app-1.2/.
    /// Null when nothing, or more than one app, is installed there.
    static const AppEntry *ownerOf(const QList<AppEntry> &apps, const QString &exePath);

    static QString normalize(QString value);

private:
    AppCatalog();
    void scan();
    void add(const AppEntry &e, bool visible);

    QList<AppEntry> m_apps;              // visible apps
    QList<AppEntry> m_all;               // including NoDisplay (for matching)
    QHash<QString, int> m_byKey;         // normalized alias -> index in m_all
};

/// Decides whether a focused window belongs to the apps a session allows.
class AppMatcher {
public:
    explicit AppMatcher(const std::vector<std::string> &allowedApps);

    bool matches(const QString &appId, const QString &wmClass, const QString &appName) const;
    bool matches(const FocusInfo &info) const;

private:
    QSet<QString> m_aliases;
};
