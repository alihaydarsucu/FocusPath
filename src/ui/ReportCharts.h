#pragma once

// Native charts for the session report. Drawn with QPainter in the theme's
// colors so they stay crisp at any size and match the rest of the app.

#include "SessionReport.h"

#include <QDateTime>
#include <QWidget>

namespace ReportFormat {
QString duration(qint64 ms);              // "1h 05m", "12m 30s", "45s"
QColor colorFor(SessionSegment::Kind kind);
} // namespace ReportFormat

/// The session as a grid, Dayflow style: one row per app, one column per time
/// slice, cells filled where that app had focus (green when allowed, orange
/// when not). A thin lane underneath marks every distraction.
class ActivityGrid : public QWidget {
    Q_OBJECT
public:
    explicit ActivityGrid(QWidget *parent = nullptr);
    void setSegments(const QVector<SessionSegment> &segments, const QDateTime &start);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;
    bool event(QEvent *e) override;

private:
    struct Row {
        QString app;
        QVector<qint64> onMs;  // per slice, time in an allowed app
        QVector<qint64> offMs; // per slice, time in any other app
        qint64 total = 0;
    };
    struct Mark {
        qint64 at = 0; // ms from start
        qint64 ms = 0;
        QString app;
    };
    QRectF gridRect() const;
    double cellWidth() const;
    double laneTop() const;

    QVector<Row> m_rows;
    QVector<Mark> m_marks;
    QDateTime m_start;
    qint64 m_total = 0;
    qint64 m_slice = 60000;
    int m_slices = 0;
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
