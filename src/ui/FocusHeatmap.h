#pragma once

// Day x hour grid for one week. Each cell is one hour: green when it was
// mostly on task, orange when mostly off task, pale when evenly mixed, and
// lighter the fewer minutes of the hour were tracked.

#include <QDate>
#include <QVector>
#include <QWidget>

class FocusHeatmap : public QWidget
{
    Q_OBJECT
public:
    struct Cell {
        qint64 onMs = 0;
        qint64 offMs = 0;
    };

    explicit FocusHeatmap(QWidget *parent = nullptr);

    /// `cells` holds 7 * 24 entries, Monday 00:00 first. `today` is the row to
    /// emphasise (0..6) or -1.
    void setData(const QDate &weekStart, const QVector<Cell> &cells, int today);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return {360, sizeHint().height()}; }

protected:
    void paintEvent(QPaintEvent *) override;
    bool event(QEvent *e) override;

private:
    struct Geometry {
        QRectF grid;
        int firstHour = 9;
        int hours = 10;
        double cellW = 0;
        double cellH = 0;
    };
    Geometry geometry() const;
    QColor colorFor(const Cell &c) const;

    QDate m_weekStart;
    QVector<Cell> m_cells = QVector<Cell>(7 * 24);
    int m_today = -1;
    int m_firstHour = 9;
    int m_lastHour = 18; // exclusive
};
