
#pragma once

#include "InputWindow.h"
#include "OutputWindow.h"
#include "Workflow.h"
#include <QMainWindow>
#include <QStackedWidget>
#include <QDateTime>
#include <QPoint>
#include <QVector>
#include <memory>
#include "SystemController.hpp"

class InputWindow;
class OutputWindow;
class HeaderBar;
class OnboardingPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    /// `onboardingStep` >= 0 opens the welcome tour at that step (used when
    /// the window is rebuilt after a language change).
    explicit MainWindow(int onboardingStep = -1, QWidget *parent = nullptr);

    /// True while a rebuild loses nothing: the dashboard or the welcome tour
    /// is showing (so no session, break, report or form) and no dialog is open.
    bool canRebuild() const;
    /// The welcome tour's current step, or -1 when it isn't showing.
    int onboardingStep() const;

signals:
    /// Ask main() to rebuild the window in another language. `onboardingStep`
    /// is where the tour should resume, or -1 for the dashboard.
    void languageChangeRequested(const QString &code, int onboardingStep);
    /// Ask main() to rebuild the window with another appearance mode
    /// ("system", "light" or "dark").
    void themeChangeRequested(const QString &code);
    /// The dashboard was opened or the About dialog closed; see canRebuild().
    void rebuildPossible();

public slots:
    /// Starts a new focus session from a plan, template or past session.
    void beginSession(const Workflow &plan);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    Qt::Edges edgesAt(const QPoint &pos) const;
    void finishSession(qint64 elapsedSeconds);
    void onWorkBlockCompleted(qint64 elapsedSeconds);
    void onNextBlockRequested();
    void saveSession() const;
    void showOnboarding(int step = 0);
    void showAbout();

    HeaderBar *header{};
    QWidget *frame{};
    QStackedWidget *stack;
    InputWindow *input;
    OutputWindow *output;
    OnboardingPage *onboarding{};
    QWidget *onboardingScroll{};
    SystemController* controller;
    std::unique_ptr<Workflow> session; // the running (or last) session record
    std::unique_ptr<Workflow> runPlan; // Pomodoro plan while a run is active
    QVector<Workflow> runBlocks;       // finished work blocks of the run
    QDateTime sessionStartedAt;
};
