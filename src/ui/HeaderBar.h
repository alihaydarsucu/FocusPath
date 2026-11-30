#pragma once

// GNOME-style header bar (client-side decoration title bar).
// Holds the section title/subtitle, optional page actions and the window
// controls on the right. Dragging the empty area moves the window.

#include <QWidget>

class QLabel;
class QHBoxLayout;

class HeaderBar : public QWidget
{
    Q_OBJECT

public:
    explicit HeaderBar(QWidget *parent = nullptr);

    void setTitle(const QString &title);
    void setSubtitle(const QString &subtitle);

    /// Insert a page-specific action just before the window controls.
    void addAction(QWidget *widget);

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    QLabel *titleLabel;
    QLabel *subtitleLabel;
    QHBoxLayout *actionLayout;
};
