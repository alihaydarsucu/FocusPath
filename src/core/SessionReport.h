#pragma once

// Everything the report screen shows, computed once from a session log.

#include "AppUsageAnalyzer.hpp"
#include "AttentionAnalyzer.hpp"

#include <QString>
#include <QVector>

#include <string>
#include <vector>

struct SessionSegment {
    enum Kind { OnTask, OffTask, Away };
    QString app;      // display label ("" when away)
    QString title;    // window title
    qint64 ms = 0;
    Kind kind = Away;
};

struct AppTotal {
    QString app;
    qint64 ms = 0;
    bool allowed = false;
};

struct SessionReport {
    QVector<SessionSegment> segments; // chronological, adjacent duplicates merged
    QVector<AppTotal> apps;           // sorted by time, descending
    AppUsageAnalyzer::AppUsageResult usage;
    AttentionAnalyzer::AttentionStats attention;
    qint64 awayMs = 0;
    qint64 trackedMs = 0;             // on + off task (+ away)
    QString logFile;

    bool isEmpty() const { return segments.isEmpty(); }

    /// Parses and analyzes a session log. Throws std::runtime_error if the
    /// log can't be read.
    static SessionReport fromLog(const QString &logFile, const std::vector<std::string> &allowedApps);
};
