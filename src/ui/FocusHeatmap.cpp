#include "FocusHeatmap.h"

#include "ReportCharts.h"
#include "Theme.h"

#include <QHelpEvent>
#include <QLinearGradient>
#include <QLocale>
#include <QPainter>
#include <QToolTip>

#include <cmath>

namespace {
constexpr int kLegendH = 30;
constexpr int kLabelW = 40;
constexpr int kAxisH = 22;
constexpr double kGap = 3.0;
constexpr double kCellH = 18.0;
constexpr qint64 kHourMs = 3600 * 1000;


QColor mix(const QColor &a, const QColor &b, double t)
{
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t,
                            a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t);
}
} // namespace

FocusHeatmap::FocusHeatmap(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(sizeHint().height());
    setMouseTracking(true);
}

QSize FocusHeatmap::sizeHint() const
{
    return {600, int(kLegendH + 7 * kCellH + 6 * kGap + kAxisH + 4)};
}

void FocusHeatmap::setData(const QDate &weekStart, const QVector<Cell> &cells, int today)
{
    m_weekStart = weekStart;
    m_cells = cells.size() == 7 * 24 ? cells : QVector<Cell>(7 * 24);
    m_today = today;

    // Always show a working day (09–18) and widen it to cover every hour
    // that actually has activity.
    m_firstHour = 9;
    m_lastHour = 18;
    for (int i = 0; i < m_cells.size(); ++i) {
        if (m_cells[i].onMs + m_cells[i].offMs <= 0)
            continue;
        const int h = i % 24;
        m_firstHour = qMin(m_firstHour, h);
        m_lastHour = qMax(m_lastHour, h + 1);
    }
    update();
}

FocusHeatmap::Geometry FocusHeatmap::geometry() const
{
    Geometry g;
    g.firstHour = m_firstHour;
    g.hours = qMax(1, m_lastHour - m_firstHour);
    g.grid = QRectF(kLabelW, kLegendH, width() - kLabelW, 7 * kCellH + 6 * kGap);
    g.cellW = (g.grid.width() - kGap * (g.hours - 1)) / g.hours;
    g.cellH = kCellH;
    return g;
}

QColor FocusHeatmap::colorFor(const Cell &c) const
{
    const qint64 total = c.onMs + c.offMs;
    if (total <= 0)
        return QColor(0, 0, 0, 12);
    // Diverging scale: all on task is green, all off task is orange, and an
    // even mix fades toward neutral instead of blending into brown.
    const double r = double(c.offMs) / double(total);
    const QColor hue = r <= 0.5 ? Theme::focus() : ReportFormat::colorFor(SessionSegment::OffTask);
    const double purity = 0.3 + 0.7 * std::abs(2.0 * r - 1.0);
    // A few minutes reads as a tint, a full hour as the solid color.
    const double volume = 0.28 + 0.72 * qMin(1.0, double(total) / double(kHourMs));
    const double strength = volume * purity;
    return mix(QColor(Qt::white), hue, strength);
}

void FocusHeatmap::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const Geometry g = geometry();

    QFont small = font();
    small.setPixelSize(12);
    p.setFont(small);
    const QFontMetrics fm(small);

    // Legend: focused -> distracted, top right.
    {
        const double w = 180;
        const QRectF bar(width() - w, 4, w, 6);
        QLinearGradient grad(bar.topLeft(), bar.topRight());
        grad.setColorAt(0, Theme::focus());
        grad.setColorAt(0.5, QColor(0xe4, 0xe2, 0xdf));
        grad.setColorAt(1, ReportFormat::colorFor(SessionSegment::OffTask));
        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawRoundedRect(bar, 3, 3);
        p.setPen(Theme::textSecondary());
        const QRectF text(bar.left(), bar.bottom() + 2, w, 16);
        p.drawText(text, Qt::AlignLeft | Qt::AlignVCenter, tr("Focused"));
        p.drawText(text, Qt::AlignRight | Qt::AlignVCenter, tr("Distracted"));
    }

    // Rows.
    for (int d = 0; d < 7; ++d) {
        const double y = g.grid.top() + d * (g.cellH + kGap);
        QFont lf = small;
        if (d == m_today)
            lf.setWeight(QFont::DemiBold);
        p.setFont(lf);
        p.setPen(d == m_today ? Theme::textPrimary() : Theme::textSecondary());
        p.drawText(QRectF(0, y, kLabelW - 8, g.cellH), Qt::AlignLeft | Qt::AlignVCenter,
                   QLocale().dayName(d + 1, QLocale::ShortFormat));

        p.setPen(Qt::NoPen);
        for (int h = 0; h < g.hours; ++h) {
            const Cell &c = m_cells[d * 24 + g.firstHour + h];
            p.setBrush(colorFor(c));
            p.drawRoundedRect(QRectF(g.grid.left() + h * (g.cellW + kGap), y, g.cellW, g.cellH), 3, 3);
        }
    }

    // Hour axis; thin out labels when cells get narrow. The first and last are
    // pushed in by half a label to stay inside the widget.
    p.setFont(small);
    p.setPen(Theme::textMuted());
    const int labelW = fm.horizontalAdvance("00:00") + 8;
    const int every = qMax(1, int(std::ceil(1.5 * labelW / (g.cellW + kGap))));
    for (int h = 0; h <= g.hours; h += every) {
        const double x = g.grid.left() + h * (g.cellW + kGap) - (h == g.hours ? kGap : 0);
        const QString t = QString("%1:00").arg(g.firstHour + h, 2, 10, QChar('0'));
        QRectF r(x - labelW / 2.0, g.grid.bottom() + 4, labelW, 16);
        if (r.left() < g.grid.left() - 4)
            r.moveLeft(g.grid.left());
        if (r.right() > width())
            r.moveRight(width());
        p.drawText(r, Qt::AlignCenter, t);
    }
}

bool FocusHeatmap::event(QEvent *e)
{
    if (e->type() != QEvent::ToolTip)
        return QWidget::event(e);

    auto *he = static_cast<QHelpEvent *>(e);
    const Geometry g = geometry();
    const QPointF pos = he->pos();
    if (g.grid.contains(pos)) {
        const int h = int((pos.x() - g.grid.left()) / (g.cellW + kGap));
        const int d = int((pos.y() - g.grid.top()) / (g.cellH + kGap));
        if (h >= 0 && h < g.hours && d >= 0 && d < 7) {
            const int hour = g.firstHour + h;
            const Cell &c = m_cells[d * 24 + hour];
            const QString when = QString("%1 %2:00–%3:00")
                                     .arg(m_weekStart.isValid()
                                              ? QLocale().toString(m_weekStart.addDays(d), "ddd d MMM")
                                              : QLocale().dayName(d + 1, QLocale::ShortFormat))
                                     .arg(hour, 2, 10, QChar('0'))
                                     .arg(hour + 1, 2, 10, QChar('0'));
            QString tip = "<b>" + when + "</b><br>";
            if (c.onMs + c.offMs <= 0)
                tip += tr("No session");
            else
                tip += tr("%1 on task · %2 off task")
                           .arg(ReportFormat::duration(c.onMs), ReportFormat::duration(c.offMs));
            QToolTip::showText(he->globalPos(), tip, this);
            return true;
        }
    }
    QToolTip::hideText();
    e->ignore();
    return true;
}
