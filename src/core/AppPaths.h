#pragma once

// Single source of truth for where FocusPath keeps its data.
//
// Data lives in the per-user data directory (~/.local/share/FocusPath on Linux)
// instead of next to the executable, so rebuilding or deleting build/ never
// loses sessions, logs or reports. FOCUSPATH_DATA_DIR overrides the location
// (handy for tests and screenshots with sample data).

#include <QDir>
#include <QStandardPaths>
#include <QString>

namespace AppPaths {

inline QString dataDir()
{
    const QByteArray overrideDir = qgetenv("FOCUSPATH_DATA_DIR");
    QString dir = overrideDir.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/FocusPath"
        : QString::fromLocal8Bit(overrideDir);
    QDir().mkpath(dir);
    return dir;
}

inline QString subDir(const char *name)
{
    const QString dir = dataDir() + "/" + QLatin1String(name);
    QDir().mkpath(dir);
    return dir;
}

inline QString workflowsDir() { return subDir("workflows"); }
inline QString logsDir()      { return subDir("logs"); }
inline QString resultsDir()   { return subDir("results"); }

} // namespace AppPaths
