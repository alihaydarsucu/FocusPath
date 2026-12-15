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
        p.setPen(QPen(color_.isValid() ? color_ : Theme::accentText(), kThickness, Qt::SolidLine, Qt::RoundCap));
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
        // Stack value and caption as one block centred in the ring, measured
        // from the real font metrics so they never overlap.
        QFont capFont = font();
        capFont.setPixelSize(qMax(11, static_cast<int>(side * 0.06)));
        const QFontMetricsF timeFm(timeFont), capFm(capFont);
        const qreal timeH = timeFm.ascent() + timeFm.descent() * 0.4;
        const qreal capH = capFm.height();
        const qreal spacing = side * 0.02;
        const qreal top = ring.center().y() - (timeH + spacing + capH) / 2.0;

        p.drawText(QRectF(ring.left(), top, ring.width(), timeH),
                   Qt::AlignHCenter | Qt::AlignBottom, timeText_);
        p.setFont(capFont);
        p.setPen(Theme::textMuted());
        p.drawText(QRectF(ring.left(), top + timeH + spacing, ring.width(), capH),
                   Qt::AlignHCenter | Qt::AlignTop, caption_);
    }
}

void ProgressRing::setColor(const QColor &color)
{
    color_ = color;
    update();
}
