#pragma once

// Left navigation rail. A vertical list of symbolic-icon rows, one per section,
// plus the FocusPath brand at the top.

#include <QWidget>
#include <QVector>

class QPushButton;

class Sidebar : public QWidget
{
    Q_OBJECT

public:
    explicit Sidebar(QWidget *parent = nullptr);

    void setCurrentIndex(int index);
    /// No section highlighted (e.g. while a report or session is shown).
    void clearSelection();
    /// Icons only, for narrow windows (e.g. tiled to half the screen).
    void setCompact(bool compact);

signals:
    void pageRequested(int index);
    void aboutRequested();

private:
    QPushButton *makeNavButton(const QString &icon, const QString &text, int index);

    QVector<QPushButton *> buttons;
    QPushButton *aboutButton{};
    QWidget *brandRow{};
    bool m_compact = false;
    int currentIndex = 0;
};
