#pragma once

// First-run welcome: what FocusPath does, getting window tracking to work on
// this desktop, adding an AppImage to the applications menu, and a nudge
// towards the first session. Shown once; About can bring it back.

#include <QVector>
#include <QWidget>

class QLabel;
class QPushButton;
class QStackedWidget;
class SystemController;

class OnboardingPage : public QWidget
{
    Q_OBJECT
public:
    explicit OnboardingPage(SystemController *controller, QWidget *parent = nullptr);

    /// Goes back to the first step and refreshes the tracking status.
    void restart();

    static bool isDone();
    static void setDone(bool done);

signals:
    /// `startSession` is true when the user chose to start a first session.
    void finished(bool startSession);

private:
    QWidget *buildWelcome();
    QWidget *buildTracking();
    QWidget *buildMenu();
    QWidget *buildReady();
    void goTo(int index);
    void refreshTracking();
    void refreshMenu();

    SystemController *controller;
    QStackedWidget *steps{};
    QVector<QLabel *> dots;
    QLabel *stepLabel{};
    QPushButton *backBtn{};
    QPushButton *nextBtn{};
    QPushButton *skipBtn{};

    QLabel *trackStatus{};
    QLabel *trackText{};
    QPushButton *trackAction{};

    QLabel *menuStatus{};
    QPushButton *menuAction{};
};
