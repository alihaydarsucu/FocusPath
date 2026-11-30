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
    /// `canChangeLanguage` is false while a session runs: switching rebuilds
    /// the window.
    explicit AboutDialog(bool canChangeLanguage, QWidget *parent = nullptr);

signals:
    void tourRequested();
    /// A different interface language was picked; the dialog closes.
    void languageChosen(const QString &code);

private:
    void refreshMenuRow();

    QLabel *menuState{};
    QPushButton *menuButton{};
};
