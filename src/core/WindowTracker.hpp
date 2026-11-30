#pragma once

#include "FocusSource.h"

#include <QElapsedTimer>
#include <QFile>
#include <QString>

// Turns a stream of "what is focused now" samples into a JSONL log of focus
// segments. One log file per focus session:
//
//   {"window_id":0,"window_class":"firefox","window_title":"...",
//    "app_id":"firefox-esr.desktop","app_name":"Firefox ESR",
//    "duration_ms":12345,"ended_at":1764380000}
//
// A segment ends when the focused app or its title changes, and when the
// session stops (so the final segment is never lost).
class WindowTracker {
public:
    explicit WindowTracker(FocusSource &source);
    ~WindowTracker();

    bool begin(const QString &logPath);
    void tick();
    void end();

    bool isActive() const { return m_out.isOpen(); }
    QString logPath() const { return m_out.fileName(); }
    const FocusInfo &currentFocus() const { return m_current; }

private:
    void writeSegment(const FocusInfo &info, qint64 ms);

    FocusSource &m_source;
    QFile m_out;
    FocusInfo m_current;
    QElapsedTimer m_segment;
};
