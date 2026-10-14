#ifndef CLICKABLEFRAME_H
#define CLICKABLEFRAME_H

#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QEvent>

class ClickableFrame : public QFrame {
    Q_OBJECT

public:
    explicit ClickableFrame(
        const QString& title,
        const QString& iconPath,
        QWidget* parent = nullptr
        );

signals:
    void clicked();

protected:
    void mousePressEvent(QMouseEvent* event) override;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent* event) override;
#else
    void enterEvent(QEvent* event) override;
#endif
    void leaveEvent(QEvent* event) override;

private:
    QLabel* iconLabel;
    QLabel* titleLabel;

    void setNormalStyle();
    void setHoverStyle();
};

#endif
