#include "WeeklyBarChart.h"
#include "Theme.h"

#include <QPainter>
#include <QPainterPath>
#include <algorithm>

WeeklyBarChart::WeeklyBarChart(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    setMinimumHeight(140);
}

void WeeklyBarChart::setData(const QStringList &labels,
                             const QVector<double> &values,
                             const QString &unit,
                             int highlight)
{
    m_labels = labels;
    m_values = values;
    m_unit = unit;
    m_highlight = highlight;
    update();
}

void WeeklyBarChart::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int n = m_values.size();
    if (n == 0)
        return;

    const int labelArea = 20;
    const int topArea = 18;
    const int chartTop = topArea;
    const int chartBottom = height() - labelArea;
    const int chartHeight = chartBottom - chartTop;

    const double maxValue = std::max(1.0, *std::max_element(m_values.constBegin(), m_values.constEnd()));
    const QColor barColor = Theme::accentText();

    const double slot = double(width()) / n;
    const double barWidth = std::min(28.0, slot * 0.55);

    QFont labelFont = font();
    labelFont.setPointSizeF(9.0);
    p.setFont(labelFont);

    for (int i = 0; i < n; ++i) {
        const double centerX = slot * (i + 0.5);
        const double ratio = m_values[i] / maxValue;
        const int barH = int(ratio * (chartHeight - 8));
        const QRectF bar(centerX - barWidth / 2.0, chartBottom - barH, barWidth, barH);

        // Empty days get a short stub on the baseline, not a full-height
        // placeholder bar: an empty week should look empty.
        p.setPen(Qt::NoPen);
        if (barH > 0) {
            QColor c = barColor;
            if (m_highlight >= 0 && m_highlight != i)
                c.setAlpha(170);
            p.setBrush(c);
            p.drawRoundedRect(bar, 4, 4);
        } else {
            p.setBrush(Theme::border());
            p.drawRoundedRect(QRectF(bar.left(), chartBottom - 3, barWidth, 3), 1.5, 1.5);
        }

        // Value above the bar.
        if (m_values[i] > 0) {
            p.setPen(Theme::textSecondary());
            p.drawText(QRectF(centerX - slot / 2, bar.top() - 16, slot, 14),
                       Qt::AlignHCenter | Qt::AlignBottom,
                       (m_unit.contains(QLatin1String("%1")) ? m_unit.arg(int(m_values[i]))
                                                                : QString::number(int(m_values[i])) + m_unit));
        }

        // Day label.
        p.setPen(m_highlight == i ? Theme::textPrimary() : Theme::textMuted());
        QFont f = labelFont;
        f.setWeight(m_highlight == i ? QFont::DemiBold : QFont::Normal);
        p.setFont(f);
        p.drawText(QRectF(centerX - slot / 2, chartBottom + 2, slot, labelArea - 2),
                   Qt::AlignHCenter | Qt::AlignTop,
                   i < m_labels.size() ? m_labels[i] : QString());
        p.setFont(labelFont);
    }
}
