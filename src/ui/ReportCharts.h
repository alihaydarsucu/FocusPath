#pragma once

// Native charts for the session report. Drawn with QPainter in the theme's
// colors so they stay crisp at any size and match the rest of the app.

#include "SessionReport.h"

#include <QWidget>

namespace ReportFormat {
QString duration(qint64 ms);              // "1h 05m", "12m 30s", "45s"
QColor colorFor(SessionSegment::Kind kind);
} // namespace ReportFormat

/// Session from start to end as one strip: on task, off task, away.
class SessionTimeline : public QWidget {
    Q_OBJECT
public:
    explicit SessionTimeline(QWidget *parent = nullptr);
    void setSegments(const QVector<SessionSegment> &segments);

    QSize sizeHint() const override { return {600, 84}; }

protected:
    void paintEvent(QPaintEvent *) override;
    bool event(QEvent *e) override;

private:
    QRectF stripRect() const;
    QVector<QRectF> layoutSegments() const;

    QVector<SessionSegment> m_segments;
    qint64 m_total = 0;
};

/// Time per app as horizontal bars, allowed apps in the accent color.
class AppUsageBars : public QWidget {
    Q_OBJECT
public:
    explicit AppUsageBars(QWidget *parent = nullptr);
    void setApps(const QVector<AppTotal> &apps, int maxRows = 8);

    QSize sizeHint() const override;
    bool hasHeightForWidth() const override { return false; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<AppTotal> m_rows;
    qint64 m_total = 0;
};
