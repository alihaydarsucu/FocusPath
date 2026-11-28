#include "ProgressRing.h"
#include "Theme.h"

#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace {
constexpr int kThickness = 10;
constexpr int kPadding = kThickness / 2 + 1;
} // namespace

ProgressRing::ProgressRing(QWidget *parent)
    : QWidget(parent), timeText_("00:00")
{
    setAttribute(Qt::WA_TranslucentBackground, true);
    progress_ = 0.0;
}

void ProgressRing::setProgress(double fraction)
{
    progress_ = qBound(0.0, fraction, 1.0);
    update();
}

void ProgressRing::setTimeText(const QString &text)
{
    timeText_ = text;
    update();
}

void ProgressRing::setCaption(const QString &text)
{
    caption_ = text;
    update();
}

QSize ProgressRing::sizeHint() const { return {300, 300}; }
QSize ProgressRing::minimumSizeHint() const { return {180, 180}; }

void ProgressRing::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int side = qMin(width(), height());
    QRectF ring(QPointF((width() - side) / 2.0 + kPadding,
                        (height() - side) / 2.0 + kPadding),
                QSizeF(side - 2 * kPadding, side - 2 * kPadding));

    // Track.
    p.setPen(QPen(Theme::border(), kThickness, Qt::SolidLine, Qt::RoundCap));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(ring);

    // Progress arc (starts at the top, sweeps clockwise).
    if (progress_ > 0.0) {
        p.setPen(QPen(Theme::accent(), kThickness, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(ring, 90 * 16, -static_cast<int>(progress_ * 360.0 * 16));
    }

    // Centre text: big time above centre, small caption below it.
    QFont timeFont = font();
    timeFont.setPixelSize(qMax(22, static_cast<int>(side * 0.20)));
    timeFont.setBold(true);
    p.setFont(timeFont);
    p.setPen(Theme::textPrimary());

    if (caption_.isEmpty()) {
        p.drawText(ring, Qt::AlignHCenter | Qt::AlignVCenter, timeText_);
    } else {
        const int gap = static_cast<int>(side * 0.11);
        p.drawText(ring.adjusted(0, 0, 0, gap), Qt::AlignHCenter | Qt::AlignVCenter, timeText_);

        QFont capFont = font();
        capFont.setPixelSize(qMax(11, static_cast<int>(side * 0.055)));
        p.setFont(capFont);
        p.setPen(Theme::textMuted());
        p.drawText(ring.adjusted(0, gap, 0, 0), Qt::AlignHCenter | Qt::AlignVCenter, caption_);
    }
}
