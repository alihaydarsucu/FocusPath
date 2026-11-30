#include "ReportCharts.h"

#include "Theme.h"

#include <QHelpEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

#include <algorithm>

namespace {
constexpr int kRowHeight = 34;
constexpr double kMinSegmentPx = 2.0;
} // namespace

QString ReportFormat::duration(qint64 ms)
{
    const qint64 s = ms / 1000;
    if (s >= 3600)
        return QString("%1h %2m").arg(s / 3600).arg((s % 3600) / 60, 2, 10, QChar('0'));
    if (s >= 60)
        return s % 60 ? QString("%1m %2s").arg(s / 60).arg(s % 60) : QString("%1m").arg(s / 60);
    return QString("%1s").arg(s);
}

QColor ReportFormat::colorFor(SessionSegment::Kind kind)
{
    switch (kind) {
    case SessionSegment::OnTask:  return Theme::focus();   // on task = the logo green
    case SessionSegment::OffTask: return QColor(0xe0, 0x6c, 0x2e); // warm orange, distinct from accent
    case SessionSegment::Away:    break;
    }
    return QColor(0xd9, 0xd8, 0xd6);
}

// ---------------------------------------------------------------- timeline

SessionTimeline::SessionTimeline(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(sizeHint().height());
    setMouseTracking(true);
}

void SessionTimeline::setSegments(const QVector<SessionSegment> &segments)
{
    m_segments = segments;
    m_total = 0;
    for (const auto &s : segments)
        m_total += s.ms;
    update();
}

QRectF SessionTimeline::stripRect() const
{
    return QRectF(0, 8, width(), 36);
}

QVector<QRectF> SessionTimeline::layoutSegments() const
{
    QVector<QRectF> rects;
    if (m_total <= 0)
        return rects;
    const QRectF strip = stripRect();
    // Give very short segments a minimum width so quick glances stay visible,
    // and scale the rest to fit.
    double minTotal = 0, scalable = 0;
    for (const auto &s : m_segments) {
        const double w = strip.width() * double(s.ms) / double(m_total);
        if (w < kMinSegmentPx) minTotal += kMinSegmentPx;
        else scalable += w;
    }
    const double scale = scalable > 0 ? (strip.width() - minTotal) / scalable : 1.0;
    double x = strip.left();
    for (const auto &s : m_segments) {
        double w = strip.width() * double(s.ms) / double(m_total);
        w = w < kMinSegmentPx ? kMinSegmentPx : w * scale;
        rects.push_back(QRectF(x, strip.top(), w, strip.height()));
        x += w;
    }
    return rects;
}

void SessionTimeline::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF strip = stripRect();

    QPainterPath clip;
    clip.addRoundedRect(strip, 8, 8);
    p.setPen(Qt::NoPen);
    p.setBrush(ReportFormat::colorFor(SessionSegment::Away));
    p.drawPath(clip);

    if (m_total > 0) {
        p.save();
        p.setClipPath(clip);
        const QVector<QRectF> rects = layoutSegments();
        for (int i = 0; i < rects.size(); ++i) {
            p.fillRect(rects[i], ReportFormat::colorFor(m_segments[i].kind));
            // Hairline between neighbours of the same color keeps blocks readable.
            if (i > 0)
                p.fillRect(QRectF(rects[i].left(), strip.top(), 1, strip.height()),
                           QColor(255, 255, 255, 140));
        }
        p.restore();
    }

    // Time axis: start, middle, end (elapsed time).
    QFont f = font();
    f.setPointSizeF(8.5);
    p.setFont(f);
    p.setPen(Theme::textMuted());
    const QRectF axis(0, strip.bottom() + 6, width(), 16);
    p.drawText(axis, Qt::AlignLeft | Qt::AlignVCenter, "0m");
    p.drawText(axis, Qt::AlignHCenter | Qt::AlignVCenter, ReportFormat::duration(m_total / 2));
    p.drawText(axis, Qt::AlignRight | Qt::AlignVCenter, ReportFormat::duration(m_total));
}

bool SessionTimeline::event(QEvent *e)
{
    if (e->type() == QEvent::ToolTip) {
        auto *he = static_cast<QHelpEvent *>(e);
        const QVector<QRectF> rects = layoutSegments();
        for (int i = 0; i < rects.size(); ++i) {
            if (!rects[i].adjusted(-1, 0, 1, 0).contains(he->pos()))
                continue;
            const SessionSegment &s = m_segments[i];
            const QString what = s.kind == SessionSegment::Away
                                     ? (s.app.isEmpty() ? QString("Away") : s.app)
                                     : s.app;
            const QString state = s.kind == SessionSegment::OnTask   ? "on task"
                                  : s.kind == SessionSegment::OffTask ? "off task"
                                                                      : "not counted";
            QString tip = QString("<b>%1</b> · %2<br>%3")
                              .arg(what.toHtmlEscaped(), ReportFormat::duration(s.ms), state);
            if (!s.title.isEmpty())
                tip += "<br><span style='color:" + Theme::hex(Theme::textMuted()) + "'>" + s.title.left(80).toHtmlEscaped() + "</span>";
            QToolTip::showText(he->globalPos(), tip, this);
            return true;
        }
        QToolTip::hideText();
        e->ignore();
        return true;
    }
    return QWidget::event(e);
}

// ---------------------------------------------------------------- app bars

AppUsageBars::AppUsageBars(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void AppUsageBars::setApps(const QVector<AppTotal> &apps, int maxRows)
{
    m_rows.clear();
    m_total = 0;
    for (const auto &a : apps)
        m_total += a.ms;

    for (int i = 0; i < apps.size(); ++i) {
        if (i < maxRows - 1 || apps.size() <= maxRows) {
            m_rows.push_back(apps[i]);
        } else {
            // Fold the long tail into one "Other" row.
            AppTotal other{QString("%1 other apps").arg(apps.size() - i), 0, false};
            for (int j = i; j < apps.size(); ++j)
                other.ms += apps[j].ms;
            m_rows.push_back(other);
            break;
        }
    }
    setFixedHeight(sizeHint().height());
    update();
}

QSize AppUsageBars::sizeHint() const
{
    return {600, qMax(1, int(m_rows.size())) * kRowHeight};
}

void AppUsageBars::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    if (m_rows.isEmpty() || m_total <= 0)
        return;

    const qint64 maxMs = std::max_element(m_rows.cbegin(), m_rows.cend(),
                                          [](const AppTotal &a, const AppTotal &b) { return a.ms < b.ms; })->ms;
    const int nameW = qMin(200, width() / 3);
    const int valueW = 120;
    const double barMaxW = qMax(40, width() - nameW - valueW - 24);
    const QFontMetrics fm(font());

    for (int i = 0; i < m_rows.size(); ++i) {
        const AppTotal &r = m_rows[i];
        const int y = i * kRowHeight;
        const QRect nameRect(0, y, nameW, kRowHeight);
        p.setPen(Theme::textPrimary());
        p.drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter,
                   fm.elidedText(r.app, Qt::ElideRight, nameW - 8));

        const QRectF track(nameW + 8, y + kRowHeight / 2.0 - 5, barMaxW, 10);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 14));
        p.drawRoundedRect(track, 5, 5);
        const double w = qMax(6.0, barMaxW * double(r.ms) / double(maxMs));
        p.setBrush(r.allowed ? Theme::focus() : ReportFormat::colorFor(SessionSegment::OffTask));
        p.drawRoundedRect(QRectF(track.left(), track.top(), w, track.height()), 5, 5);

        const QRect valueRect(int(track.right()) + 12, y, valueW, kRowHeight);
        p.setPen(Theme::textSecondary());
        p.drawText(valueRect, Qt::AlignLeft | Qt::AlignVCenter,
                   QString("%1  ·  %2%").arg(ReportFormat::duration(r.ms))
                       .arg(qRound(100.0 * double(r.ms) / double(m_total))));
    }
}
