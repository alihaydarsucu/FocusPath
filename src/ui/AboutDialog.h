#pragma once

// Version, credits, where data lives, the applications-menu entry (AppImage
// only) and a way back into the welcome tour.

#include <QDialog>

class QLabel;
class QPushButton;

class AboutDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AboutDialog(QWidget *parent = nullptr);

signals:
    void tourRequested();

private:
    void refreshMenuRow();

    QLabel *menuState{};
    QPushButton *menuButton{};
};
