#include "ReportCharts.h"

#include "IconProvider.h"
#include "Theme.h"

#include <QCoreApplication>
#include <QHelpEvent>
#include <QPainter>
#include <QPainterPath>
#include <QToolTip>

#include <QHash>

#include <algorithm>
#include <iterator>

namespace {
constexpr int kRowHeight = 34;
constexpr int kIconSize = 18;
} // namespace

QString ReportFormat::duration(qint64 ms)
{
    const qint64 s = ms / 1000;
    if (s >= 3600)
        return QCoreApplication::translate("Duration", "%1h %2m").arg(s / 3600).arg((s % 3600) / 60, 2, 10, QChar('0'));
    if (s >= 60)
        return s % 60 ? QCoreApplication::translate("Duration", "%1m %2s").arg(s / 60).arg(s % 60)
                      : QCoreApplication::translate("Duration", "%1m").arg(s / 60);
    return QCoreApplication::translate("Duration", "%1s").arg(s);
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

// ---------------------------------------------------------------- activity grid

namespace {
constexpr int kGridLabelW = 150;
constexpr double kCellH = 16.0;
constexpr double kCellGap = 3.0;
constexpr int kMaxSlices = 48;
constexpr int kMaxAppRows = 5;
constexpr qint64 kDistractionMs = 5000; // same threshold as AttentionAnalyzer
} // namespace

ActivityGrid::ActivityGrid(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMouseTracking(true);
    setFixedHeight(sizeHint().height());
}

QSize ActivityGrid::sizeHint() const
{
    const int rows = qMax(1, int(m_rows.size()));
    // rows + distraction lane + time axis
    return {600, int(rows * kCellH + (rows - 1) * kCellGap + 14 + 8 + 8 + 20)};
}

void ActivityGrid::setSegments(const QVector<SessionSegment> &segments, const QDateTime &start)
{
    m_start = start;
    m_rows.clear();
    m_marks.clear();
    m_total = 0;
    for (const auto &s : segments)
        m_total += s.ms;

    // Pick the slice length so the session spans at most kMaxSlices columns.
    static const qint64 slices[] = {15, 30, 60, 120, 300, 600, 900, 1800, 3600, 7200};
    m_slice = slices[std::size(slices) - 1] * 1000;
    for (qint64 sec : slices) {
        if (m_total <= sec * 1000 * kMaxSlices) {
            m_slice = sec * 1000;
            break;
        }
    }
    m_slices = m_total > 0 ? int((m_total + m_slice - 1) / m_slice) : 0;

    // Totals per app decide which apps get their own row.
    QHash<QString, qint64> perApp;
    for (const auto &s : segments)
        if (s.kind != SessionSegment::Away && !s.app.isEmpty())
            perApp[s.app] += s.ms;
    QStringList order = perApp.keys();
    std::sort(order.begin(), order.end(),
              [&](const QString &a, const QString &b) { return perApp[a] > perApp[b]; });
    const bool fold = order.size() > kMaxAppRows;
    const int named = fold ? kMaxAppRows - 1 : int(order.size());
    QHash<QString, int> rowOf;
    for (int i = 0; i < order.size(); ++i)
        rowOf[order[i]] = qMin(i, named);
    for (int i = 0; i < named; ++i)
        m_rows.push_back({order[i], QVector<qint64>(m_slices), QVector<qint64>(m_slices), 0});
    if (fold)
        m_rows.push_back({tr("%n other app(s)", nullptr, int(order.size() - named)),
                          QVector<qint64>(m_slices), QVector<qint64>(m_slices), 0});

    // Spread every segment over the slices it overlaps.
    qint64 t = 0;
    for (const auto &s : segments) {
        const qint64 begin = t;
        t += s.ms;
        if (s.kind == SessionSegment::Away || s.app.isEmpty())
            continue;
        if (s.kind == SessionSegment::OffTask && s.ms >= kDistractionMs)
            m_marks.push_back({begin, s.ms, s.app});
        Row &row = m_rows[rowOf.value(s.app)];
        row.total += s.ms;
        for (qint64 at = begin; at < t;) {
            const int i = int(at / m_slice);
            const qint64 sliceEnd = qint64(i + 1) * m_slice;
            const qint64 part = qMin(t, sliceEnd) - at;
            (s.kind == SessionSegment::OnTask ? row.onMs : row.offMs)[qMin(i, m_slices - 1)] += part;
            at += part;
        }
    }

    setFixedHeight(sizeHint().height());
    update();
}

QRectF ActivityGrid::gridRect() const
{
    const int rows = qMax(1, int(m_rows.size()));
    return QRectF(kGridLabelW, 0, width() - kGridLabelW, rows * kCellH + (rows - 1) * kCellGap);
}

double ActivityGrid::cellWidth() const
{
    if (m_slices <= 0)
        return 0;
    return (gridRect().width() - kCellGap * (m_slices - 1)) / m_slices;
}

double ActivityGrid::laneTop() const
{
    return gridRect().bottom() + 14;
}

void ActivityGrid::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF grid = gridRect();
    const double cw = cellWidth();

    QFont small = font();
    small.setPixelSize(12);
    p.setFont(small);
    const QFontMetrics fm(small);
    const QColor on = Theme::focus();
    const QColor off = ReportFormat::colorFor(SessionSegment::OffTask);
    const QColor empty(0, 0, 0, 12);

    for (int r = 0; r < m_rows.size(); ++r) {
        const Row &row = m_rows[r];
        const double y = grid.top() + r * (kCellH + kCellGap);

        // Label: app icon + name, right-aligned against the grid.
        const QIcon icon = IconProvider::appIcon(row.app);
        int textRight = kGridLabelW - 12;
        if (!icon.isNull()) {
            icon.paint(&p, QRect(textRight - 14, int(y + 1), 14, 14));
            textRight -= 20;
        }
        p.setPen(Theme::textSecondary());
        p.drawText(QRectF(0, y, textRight, kCellH), Qt::AlignRight | Qt::AlignVCenter,
                   fm.elidedText(row.app, Qt::ElideRight, textRight - 4));

        p.setPen(Qt::NoPen);
        for (int i = 0; i < m_slices; ++i) {
            const qint64 used = row.onMs[i] + row.offMs[i];
            QColor c = empty;
            if (used > 0) {
                c = row.onMs[i] >= row.offMs[i] ? on : off;
                // A slice the app only touched briefly reads lighter.
                const qint64 len = i == m_slices - 1 ? m_total - qint64(i) * m_slice : m_slice;
                c.setAlphaF(0.35 + 0.65 * qMin(1.0, double(used) / double(qMax<qint64>(1, len))));
            }
            p.setBrush(c);
            p.drawRoundedRect(QRectF(grid.left() + i * (cw + kCellGap), y, cw, kCellH), 3, 3);
        }
    }

    // Distraction lane.
    const QRectF lane(grid.left(), laneTop(), grid.width(), 8);
    p.setPen(Theme::textMuted());
    p.drawText(QRectF(0, lane.top() - 4, kGridLabelW - 12, 16), Qt::AlignRight | Qt::AlignVCenter,
               tr("Distractions"));
    p.setPen(Qt::NoPen);
    p.setBrush(empty);
    p.drawRoundedRect(lane, 4, 4);
    p.setBrush(off);
    if (m_total > 0) {
        for (const Mark &m : m_marks) {
            const double x = lane.left() + lane.width() * double(m.at) / double(m_total);
            const double w = qMax(4.0, lane.width() * double(m.ms) / double(m_total));
            p.drawRoundedRect(QRectF(x, lane.top(), qMin(w, lane.right() - x), lane.height()), 4, 4);
        }
    }

    // Time axis: wall-clock times when the start is known, else elapsed.
    p.setPen(Theme::textMuted());
    const QRectF axis(grid.left(), lane.bottom() + 6, grid.width(), 16);
    if (m_total <= 0)
        return;
    auto xAt = [&](qint64 ms) { return axis.left() + axis.width() * double(ms) / double(m_total); };
    auto drawAt = [&](qint64 ms, const QString &text) {
        const int w = fm.horizontalAdvance(text) + 6;
        QRectF r(xAt(ms) - w / 2.0, axis.top(), w, axis.height());
        if (r.left() < axis.left()) r.moveLeft(axis.left());
        if (r.right() > axis.right()) r.moveRight(axis.right());
        p.drawText(r, Qt::AlignCenter, text);
    };
    if (m_start.isValid()) {
        static const int steps[] = {1, 2, 5, 10, 15, 30, 60, 120, 240};
        int step = steps[std::size(steps) - 1];
        for (int st : steps)
            if (m_total / (qint64(st) * 60000) <= 6) { step = st; break; }
        const qint64 startMs = m_start.toMSecsSinceEpoch();
        const qint64 stepMs = qint64(step) * 60000;
        // Align ticks to the clock in local time.
        const qint64 offset = qint64(m_start.offsetFromUtc()) * 1000;
        qint64 tick = ((startMs + offset + stepMs - 1) / stepMs) * stepMs - offset;
        const int minGap = fm.horizontalAdvance("00:00") + 12;
        double lastX = -1e9;
        for (; tick <= startMs + m_total; tick += stepMs) {
            const double x = xAt(tick - startMs);
            if (x - lastX < minGap)
                continue;
            drawAt(tick - startMs, QDateTime::fromMSecsSinceEpoch(tick).toString("HH:mm"));
            lastX = x;
        }
    } else {
        drawAt(0, "0m");
        drawAt(m_total / 2, ReportFormat::duration(m_total / 2));
        drawAt(m_total, ReportFormat::duration(m_total));
    }
}

bool ActivityGrid::event(QEvent *e)
{
    if (e->type() != QEvent::ToolTip)
        return QWidget::event(e);
    auto *he = static_cast<QHelpEvent *>(e);
    const QRectF grid = gridRect();
    const double cw = cellWidth();
    const QPointF pos = he->pos();
    auto clock = [&](qint64 ms) {
        return m_start.isValid() ? m_start.addMSecs(ms).toString("HH:mm")
                                 : ReportFormat::duration(ms);
    };

    if (grid.contains(pos) && m_slices > 0) {
        const int i = int((pos.x() - grid.left()) / (cw + kCellGap));
        const int r = int((pos.y() - grid.top()) / (kCellH + kCellGap));
        if (i >= 0 && i < m_slices && r >= 0 && r < m_rows.size()) {
            const Row &row = m_rows[r];
            const qint64 used = row.onMs[i] + row.offMs[i];
            const qint64 from = qint64(i) * m_slice;
            const qint64 to = qMin(m_total, from + m_slice);
            QString tip = QString("<b>%1</b><br>%2–%3 · ").arg(row.app.toHtmlEscaped(), clock(from), clock(to));
            tip += used > 0 ? QString("%1 %2").arg(ReportFormat::duration(used),
                                                    row.onMs[i] >= row.offMs[i] ? tr("on task") : tr("off task"))
                            : tr("not used");
            QToolTip::showText(he->globalPos(), tip, this);
            return true;
        }
    }
    const QRectF lane(grid.left(), laneTop() - 4, grid.width(), 16);
    if (lane.contains(pos) && m_total > 0) {
        for (const Mark &m : m_marks) {
            const double x = grid.left() + grid.width() * double(m.at) / double(m_total);
            const double w = qMax(4.0, grid.width() * double(m.ms) / double(m_total));
            if (pos.x() >= x - 2 && pos.x() <= x + w + 2) {
                QToolTip::showText(he->globalPos(),
                                   tr("<b>%1</b><br>%2 · %3 away")
                                       .arg(m.app.toHtmlEscaped(), clock(m.at), ReportFormat::duration(m.ms)),
                                   this);
                return true;
            }
        }
    }
    QToolTip::hideText();
    e->ignore();
    return true;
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
            AppTotal other{tr("%n other app(s)", nullptr, int(apps.size() - i)), 0, false};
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
    const int nameW = qMin(228, width() / 3);
    const int valueW = 120;
    const double barMaxW = qMax(40, width() - nameW - valueW - 24);
    const QFontMetrics fm(font());

    for (int i = 0; i < m_rows.size(); ++i) {
        const AppTotal &r = m_rows[i];
        const int y = i * kRowHeight;
        // App icon (blank space for the folded "other apps" row and for apps
        // the catalog doesn't know, so names stay aligned).
        const QIcon icon = IconProvider::appIcon(r.app);
        if (!icon.isNull())
            icon.paint(&p, QRect(0, y + (kRowHeight - kIconSize) / 2, kIconSize, kIconSize));
        const int textLeft = kIconSize + 10;
        const QRect nameRect(textLeft, y, nameW - textLeft, kRowHeight);
        p.setPen(Theme::textPrimary());
        p.drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter,
                   fm.elidedText(r.app, Qt::ElideRight, nameRect.width() - 8));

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
