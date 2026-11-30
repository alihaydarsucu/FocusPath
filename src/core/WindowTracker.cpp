#include "WindowTracker.hpp"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

WindowTracker::WindowTracker(FocusSource &source)
    : m_source(source)
{
}

WindowTracker::~WindowTracker()
{
    end();
}

bool WindowTracker::begin(const QString &logPath)
{
    end();
    QDir().mkpath(QFileInfo(logPath).absolutePath());
    m_out.setFileName(logPath);
    if (!m_out.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qWarning() << "[WindowTracker] Cannot open log" << logPath << m_out.errorString();
        return false;
    }
    m_current = m_source.current();
    m_segment.start();
    return true;
}

void WindowTracker::tick()
{
    if (!m_out.isOpen())
        return;

    const FocusInfo now = m_source.current();
    if (now.sameWindowState(m_current))
        return;

    writeSegment(m_current, m_segment.restart());
    m_current = now;
}

void WindowTracker::end()
{
    if (!m_out.isOpen())
        return;
    writeSegment(m_current, m_segment.elapsed());
    m_out.close();
}

void WindowTracker::writeSegment(const FocusInfo &info, qint64 ms)
{
    if (ms <= 0)
        return;

    // Empty focus = overview, lock screen or no window. It is still written
    // (as "") so the timeline has no gaps; analysis treats it as "away".
    QJsonObject entry{
        {"window_id", 0},
        {"window_class", info.wmClass},
        {"window_title", info.title},
        {"app_id", info.appId},
        {"app_name", info.appName},
        {"duration_ms", ms},
        {"ended_at", QDateTime::currentSecsSinceEpoch()},
    };
    m_out.write(QJsonDocument(entry).toJson(QJsonDocument::Compact));
    m_out.write("\n");
    m_out.flush();
}
