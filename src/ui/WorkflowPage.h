#ifndef WORKFLOWPAGE_H
#define WORKFLOWPAGE_H

#include "AppCatalog.h"
#include "FocusSource.h"

#include <QElapsedTimer>
#include <QWidget>

#include <functional>
#include <memory>

class QLabel;
class QPushButton;
class QTimer;
class ProgressRing;
class Workflow;

// The screen shown while a focus session runs: countdown ring, what is
// focused right now (on task / off task) and live focus totals.
class WorkflowPage : public QWidget
{
    Q_OBJECT

public:
    explicit WorkflowPage(QWidget *parent = nullptr);

    /// Where the page reads the currently focused window from.
    void setFocusProvider(std::function<FocusInfo()> provider);

    void start(const Workflow &workflow);
    void requestStop();

signals:
    /// The session ended (time is up or the user stopped it).
    void sessionFinished(qint64 elapsedSeconds, bool completed);
    /// Pomodoro: a work block finished by its timer; MainWindow saves it and
    /// stops tracking for the break.
    void workBlockCompleted(qint64 elapsedSeconds);
    /// Pomodoro: the break is over (or skipped); MainWindow starts the next
    /// work block's log and tracking.
    void nextBlockRequested();

private:
    enum class Phase { Work, Break };

    void tick();
    void finish(bool completed);
    void finishWorkBlock();
    void beginNextWork();
    void skipBreak();
    void applyPhaseUi();
    void updateFocusRow(const FocusInfo &info, bool onTask);

    std::function<FocusInfo()> focusProvider;
    std::unique_ptr<AppMatcher> matcher;

    QTimer *timer = nullptr;
    QElapsedTimer clock;
    qint64 totalMs = 0;
    qint64 workMs = 0;
    qint64 lastSampleMs = 0;
    qint64 focusedMs = 0;
    qint64 offTaskMs = 0;
    bool running = false;
    bool pomodoro = false;
    int breakMinutes = 5;
    int workBlocksDone = 0;
    Phase phase = Phase::Work;

    QLabel *iconLabel = nullptr;
    QLabel *nameLabel = nullptr;
    QLabel *appsLabel = nullptr;
    ProgressRing *ring = nullptr;
    QLabel *statusDot = nullptr;
    QLabel *statusText = nullptr;
    QLabel *statusDetail = nullptr;
    QLabel *focusedValue = nullptr;
    QLabel *offTaskValue = nullptr;
    QPushButton *skipBtn = nullptr;
};

#endif // WORKFLOWPAGE_H
