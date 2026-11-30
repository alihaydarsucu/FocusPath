#pragma once

// Circular progress ring used by the running-session page:
//   a thin accent arc sweeping clockwise over a light track, with a large
//   remaining-time value (and optional caption) centred inside.
// Colours come from Theme, so it follows the design system automatically.

#include <QWidget>
#include <QString>

class ProgressRing : public QWidget
{
    Q_OBJECT

public:
    explicit ProgressRing(QWidget *parent = nullptr);

    /// Progress in [0, 1].
    void setProgress(double fraction);
    /// Big text rendered in the middle of the ring (e.g. "24:12").
    void setTimeText(const QString &text);
    /// Small text under the time text (e.g. "of 30:00").
    void setCaption(const QString &text);
    /// Arc color; the accent by default.
    void setColor(const QColor &color);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor color_;
    double progress_ = 0.0;
    QString timeText_;
    QString caption_;
};
