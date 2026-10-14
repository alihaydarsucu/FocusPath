#pragma once

// Lightweight custom-painted bar chart used by the dashboard and history
// overview. Accent-filled rounded bars, dimmed when every value is zero.

#include <QVector>
#include <QStringList>
#include <QWidget>

class WeeklyBarChart : public QWidget
{
    Q_OBJECT

public:
    explicit WeeklyBarChart(QWidget *parent = nullptr);

    /// `values` are minutes; `labels` are the x-axis captions (Mon..Sun).
    /// `highlight` marks one bar (e.g. today), -1 for none.
    void setData(const QStringList &labels,
                 const QVector<double> &values,
                 const QString &unit = "m",
                 int highlight = -1);

    QSize sizeHint() const override { return QSize(300, 158); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QStringList m_labels;
    QVector<double> m_values;
    QString m_unit = "m";
    int m_highlight = -1;
};
