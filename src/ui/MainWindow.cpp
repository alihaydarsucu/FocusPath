
#include "MainWindow.h"
#include "HeaderBar.h"
#include "AboutDialog.h"
#include "OnboardingPage.h"
#include "Sidebar.h"
#include "AppPaths.h"
#include "TrackerExtension.h"
#include "Theme.h"

#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QCloseEvent>
#include <QFrame>
#include <QMessageBox>
#include <QPushButton>
#include <QMouseEvent>
#include <QVBoxLayout>
#include <QWindow>

namespace {
constexpr int kResizeMargin = 6;

Qt::CursorShape cursorForEdges(Qt::Edges edges)
{
    const bool left   = edges & Qt::LeftEdge;
    const bool right  = edges & Qt::RightEdge;
    const bool top    = edges & Qt::TopEdge;
    const bool bottom = edges & Qt::BottomEdge;

    if ((left && top) || (right && bottom)) return Qt::SizeFDiagCursor;
    if ((right && top) || (left && bottom)) return Qt::SizeBDiagCursor;
    if (left || right)   return Qt::SizeHorCursor;
    if (top || bottom)   return Qt::SizeVerCursor;
    return Qt::ArrowCursor;
}
} // namespace

MainWindow::MainWindow(int onboardingStep, QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("FocusPath");
    setMinimumSize(640, 400); // a quarter of a 1280x800 screen
    resize(1200, 800);

    frame = new QWidget(this);
    frame->setObjectName("WindowFrame");
    auto *frameLayout = new QVBoxLayout(frame);
    frameLayout->setContentsMargins(0, 0, 0, 0);

    if (!Theme::nativeFrame) {
        // Frameless client-side decoration (GNOME style). Window controls live in
        // our own header bar; move/resize are delegated to the compositor.
        setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        setAttribute(Qt::WA_TranslucentBackground);

        // Outer frame owns a transparent margin used for edge resizing.
        frame->setMouseTracking(true);
        frame->installEventFilter(this);
        frameLayout->setContentsMargins(kResizeMargin, kResizeMargin, kResizeMargin, kResizeMargin);
    }
    frameLayout->setSpacing(0);

    auto *root = new QFrame(frame);
    root->setObjectName("Root");
    root->setCursor(Qt::ArrowCursor); // don't inherit the frame's resize cursor
    auto *rootLayout = new QVBoxLayout(root);
    const int border = Theme::nativeFrame ? 0 : 1;
    rootLayout->setContentsMargins(border, border, border, border);
    rootLayout->setSpacing(0);

    header = new HeaderBar(root);
    header->setTitle(tr("Dashboard"));
    header->setSubtitle(tr("Your focus at a glance"));

    stack = new QStackedWidget(root);
    stack->setObjectName("Stack");

    input  = new InputWindow;
    output = new OutputWindow;

    stack->addWidget(input);
    input->addOutputPage(output); // keeps the sidebar visible on reports
    stack->setCurrentWidget(input);

    rootLayout->addWidget(header);
    rootLayout->addWidget(stack, 1);

    frameLayout->addWidget(root);
    setCentralWidget(frame);

    // Logs directory.
    const QString logsDir = AppPaths::logsDir();

    Q_UNUSED(logsDir);
    controller = new SystemController(this);
    output->setFocusProvider([this]() { return controller->currentFocus(); });

    // Wiring -------------------------------------------------------------
    connect(input, &InputWindow::requestOutputPage, this, &MainWindow::beginSession);

    connect(input, &InputWindow::reportRequested, this, [=](const Workflow &wf) {
        input->showOutputPage();
        output->showReportForWorkflow(wf);
    });

    connect(input, &InputWindow::sectionChanged, this,
            [=](const QString &title, const QString &subtitle) {
                header->setTitle(title);
                header->setSubtitle(subtitle);
                if (input->isDashboardShown())
                    emit rebuildPossible();
            });

    connect(output, &OutputWindow::sectionChanged, this,
            [=](const QString &title, const QString &subtitle) {
                header->setTitle(title);
                header->setSubtitle(subtitle);
            });

    connect(output, &OutputWindow::sessionFinished, this,
            [this](qint64 elapsedSeconds, bool) { finishSession(elapsedSeconds); });
    connect(output, &OutputWindow::workBlockCompleted, this, &MainWindow::onWorkBlockCompleted);
    connect(output, &OutputWindow::nextBlockRequested, this, &MainWindow::onNextBlockRequested);

    connect(output, &OutputWindow::backToDashboardRequested, this, [=]() {
        input->showDashboard();
    });

    // First run ------------------------------------------------------------
    onboarding = new OnboardingPage(controller);
    onboardingScroll = Theme::scrollable(onboarding);
    stack->addWidget(onboardingScroll);
    connect(onboarding, &OnboardingPage::finished, this, [this](bool startSession) {
        stack->setCurrentWidget(input);
        if (startSession)
            input->showPage(1);
        else
            input->showDashboard();
    });
    if (auto *sidebar = input->findChild<Sidebar *>())
        connect(sidebar, &Sidebar::aboutRequested, this, &MainWindow::showAbout);
    connect(onboarding, &OnboardingPage::languageChosen, this,
            &MainWindow::languageChangeRequested);
    if (onboardingStep >= 0)
        showOnboarding(onboardingStep);
    else if (!OnboardingPage::isDone())
        showOnboarding();
}

void MainWindow::showOnboarding(int step)
{
    onboarding->restart(step);
    stack->setCurrentWidget(onboardingScroll);
    header->setTitle(tr("Welcome"));
    header->setSubtitle(tr("Set up FocusPath in a minute"));
}

void MainWindow::showAbout()
{
    AboutDialog dialog(!controller->isRunning(), this);
    connect(&dialog, &AboutDialog::tourRequested, this, [this] { showOnboarding(); });
    QString language;
    QString theme;
    connect(&dialog, &AboutDialog::languageChosen, this,
            [&language](const QString &code) { language = code; });
    connect(&dialog, &AboutDialog::themeChosen, this,
            [&theme](const QString &code) { theme = code; });
    dialog.exec();
    // Rebuild after the dialog is gone, so it isn't destroyed with its parent
    // while still on the stack.
    if (!language.isEmpty())
        emit languageChangeRequested(language, -1);
    if (!theme.isEmpty())
        emit themeChangeRequested(theme);
    emit rebuildPossible();
}

int MainWindow::onboardingStep() const
{
    return stack->currentWidget() == onboardingScroll ? onboarding->currentStep() : -1;
}

bool MainWindow::canRebuild() const
{
    return !QApplication::activeModalWidget() && !QApplication::activePopupWidget()
           && (onboardingStep() >= 0 || input->isDashboardShown());
}

Qt::Edges MainWindow::edgesAt(const QPoint &pos) const
{
    Qt::Edges edges;
    if (!frame)
        return edges;

    const int w = frame->width();
    const int h = frame->height();

    if (pos.x() <= kResizeMargin)      edges |= Qt::LeftEdge;
    if (pos.x() >= w - kResizeMargin)  edges |= Qt::RightEdge;
    if (pos.y() <= kResizeMargin)      edges |= Qt::TopEdge;
    if (pos.y() >= h - kResizeMargin)  edges |= Qt::BottomEdge;
    return edges;
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == frame) {
        switch (event->type()) {
        case QEvent::MouseMove: {
            auto *me = static_cast<QMouseEvent *>(event);
            const Qt::Edges edges = edgesAt(me->position().toPoint());
            if (edges)
                frame->setCursor(cursorForEdges(edges));
            else
                frame->unsetCursor();
            break;
        }
        case QEvent::MouseButtonPress: {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                const Qt::Edges edges = edgesAt(me->position().toPoint());
                if (edges && window() && window()->windowHandle()) {
                    window()->windowHandle()->startSystemResize(edges);
                    return true;
                }
            }
            break;
        }
        default:
            break;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::beginSession(const Workflow &plan)
{
    if (controller->isRunning()) {
        QMessageBox::information(this, tr("Session in progress"),
                                 tr("Finish the current focus session before starting another one."));
        return;
    }
    const QString problem = controller->trackingProblem();
    if (!problem.isEmpty()) {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle(tr("FocusPath can't track windows"));
        QPushButton *install = nullptr;
        if (controller->backendName() == QLatin1String("gnome-shell")) {
            const bool installed = TrackerExtension::isInstalled();
            box.setText(installed ? tr("The FocusPath Tracker extension is installed but not running yet.")
                                  : tr("On GNOME Wayland, FocusPath needs its small Tracker extension "
                                       "to see which app is focused."));
            box.setInformativeText(installed ? tr("Log out and back in once, then start the session again.")
                                             : tr("It only reports the focused window to FocusPath and "
                                                  "sends nothing anywhere else. After installing, log out "
                                                  "and back in once."));
            if (!installed)
                install = box.addButton(tr("Install tracker"), QMessageBox::AcceptRole);
        } else {
            box.setText(problem);
        }
        box.addButton(install ? QMessageBox::Cancel : QMessageBox::Ok);
        box.exec();
        if (install && box.clickedButton() == static_cast<QAbstractButton *>(install)) {
            const QString error = TrackerExtension::install();
            if (error.isEmpty())
                QMessageBox::information(this, tr("Tracker installed"),
                                         tr("Log out and back in once. FocusPath will then track "
                                            "focused apps automatically."));
            else
                QMessageBox::warning(this, tr("Could not install the tracker"), error);
        }
        return;
    }

    runBlocks.clear();
    runPlan.reset();
    if (plan.getPomodoro())
        runPlan = std::make_unique<Workflow>(plan);

    session = std::make_unique<Workflow>(plan);
    session->restampAsNewSession();

    const QString logPath = AppPaths::logsDir() + "/" + QString::fromStdString(session->getLogFile());
    if (!controller->start(logPath)) {
        QMessageBox::warning(this, tr("Can't start session"),
                             tr("Could not create the session log:\n%1").arg(logPath));
        session.reset();
        runPlan.reset();
        return;
    }
    sessionStartedAt = QDateTime::currentDateTime();
    saveSession();

    input->showOutputPage();
    input->setNavigationLocked(true);
    output->startSession(*session);
}

void MainWindow::finishSession(qint64 elapsedSeconds)
{
    // Stop first: this writes the final focus segment before the report reads the log.
    controller->stop();
    input->setNavigationLocked(false);
    if (session) {
        session->setElapsedSeconds(static_cast<long>(elapsedSeconds));
        saveSession();
    }

    if (runPlan) {
        if (session)
            runBlocks.append(*session);
        session.reset();
        runPlan.reset();
        output->showPomodoroSummary(runBlocks);
        runBlocks.clear();
    } else if (session) {
        output->showReportForWorkflow(*session);
    }
    raise();
    activateWindow();
}

void MainWindow::onWorkBlockCompleted(qint64 elapsedSeconds)
{
    // A Pomodoro work block ended on time: save it, then stop tracking while
    // the break runs.
    controller->stop();
    if (!session)
        return;
    session->setElapsedSeconds(static_cast<long>(elapsedSeconds));
    saveSession();
    runBlocks.append(*session);
    session.reset();
}

void MainWindow::onNextBlockRequested()
{
    if (!runPlan)
        return;
    auto next = std::make_unique<Workflow>(*runPlan);
    next->restampAsNewSession();
    const QString logPath = AppPaths::logsDir() + "/" + QString::fromStdString(next->getLogFile());
    if (!controller->start(logPath)) {
        QMessageBox::warning(this, tr("Can't start session"),
                             tr("Could not create the session log:\n%1").arg(logPath));
        return;
    }
    session = std::move(next);
    sessionStartedAt = QDateTime::currentDateTime();
    saveSession();
}

void MainWindow::saveSession() const
{
    if (!session)
        return;
    const QString path = QString("%1/%2.json").arg(AppPaths::workflowsDir(),
                                                   QString::fromStdString(session->fileStamp()));
    Workflow::saveWorkflowToFile(*session, path);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (controller->isRunning() && session) {
        controller->stop();
        session->setElapsedSeconds(static_cast<long>(
            qMin<qint64>(sessionStartedAt.secsTo(QDateTime::currentDateTime()),
                         qint64(session->getDuration()) * 60)));
        saveSession();
    }
    QMainWindow::closeEvent(event);
}
