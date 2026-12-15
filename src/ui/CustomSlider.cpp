#include "CustomSlider.h"
#include "Theme.h"

#include <QPainter>
#include <QStyleOptionSlider>

CustomSlider::CustomSlider(Qt::Orientation orientation, QWidget *parent)
    : QSlider(orientation, parent)
{
    setMinimumHeight(28);
}

void CustomSlider::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QStyleOptionSlider opt;
    initStyleOption(&opt);

    // Track geometry (fall back to a centred 4px band when the style reports
    // nothing useful for the groove).
    QRect grooveRect = style()->subControlRect(QStyle::CC_Slider, &opt,
                                               QStyle::SC_SliderGroove, this);
    if (grooveRect.height() <= 0)
        grooveRect = rect().adjusted(0, (rect().height() - 4) / 2, 0,
                                     -(rect().height() - 4) / 2);

    const int trackThickness = 4;
    const int trackY = grooveRect.center().y() - trackThickness / 2;
    const int trackLeft = grooveRect.left() + 2;
    const int trackRight = grooveRect.right() - 2;
    const int trackWidth = trackRight - trackLeft;

    const int handleDiameter = 16;
    const int margin = handleDiameter / 2 + 2;
    const int usable = trackWidth - (handleDiameter + 4);
    const int range = maximum() - minimum();
    const int handleX = range != 0
        ? trackLeft + margin + (value() - minimum()) * usable / range
        : trackLeft + margin;

    // Unfilled track.
    painter.setPen(Qt::NoPen);
    painter.setBrush(Theme::overlayColor(0.10));
    painter.drawRoundedRect(QRect(trackLeft, trackY, trackWidth, trackThickness),
                            trackThickness / 2.0, trackThickness / 2.0);

    // Filled track.
    painter.setBrush(Theme::accent());
    const int filledWidth = qBound(0, handleX - trackLeft, trackWidth);
    painter.drawRoundedRect(QRect(trackLeft, trackY, filledWidth, trackThickness),
                            trackThickness / 2.0, trackThickness / 2.0);

    // Handle.
    const QPointF center(handleX, grooveRect.center().y());
    painter.setBrush(Theme::shadowColor(30));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(center + QPointF(0, 1), handleDiameter / 2.0 + 1,
                        handleDiameter / 2.0 + 1);

    painter.setBrush(Theme::handleBg());
    painter.setPen(QPen(Theme::accentText(), 2));
    painter.drawEllipse(center, handleDiameter / 2.0, handleDiameter / 2.0);
}
