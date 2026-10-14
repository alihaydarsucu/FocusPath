
#include "MainWindow.h"
#include "HeaderBar.h"
#include "Theme.h"

#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFrame>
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

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("FocusPath");
    setMinimumSize(1000, 640);
    resize(1200, 800);

    // Frameless client-side decoration (GNOME style). Window controls live in
    // our own header bar; move/resize are delegated to the compositor.
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    // Outer frame owns a transparent margin used for edge resizing.
    frame = new QWidget(this);
    frame->setObjectName("WindowFrame");
    frame->setMouseTracking(true);
    frame->installEventFilter(this);

    auto *frameLayout = new QVBoxLayout(frame);
    frameLayout->setContentsMargins(kResizeMargin, kResizeMargin, kResizeMargin, kResizeMargin);
    frameLayout->setSpacing(0);

    auto *root = new QFrame(frame);
    root->setObjectName("Root");
    auto *rootLayout = new QVBoxLayout(root);
    rootLayout->setContentsMargins(1, 1, 1, 1);
    rootLayout->setSpacing(0);

    header = new HeaderBar(root);
    header->setTitle("Dashboard");
    header->setSubtitle("Your focus at a glance");

    stack = new QStackedWidget(root);
    stack->setObjectName("Stack");

    input  = new InputWindow;
    output = new OutputWindow;

    stack->addWidget(input);
    stack->addWidget(output);
    stack->setCurrentWidget(input);

    rootLayout->addWidget(header);
    rootLayout->addWidget(stack, 1);

    frameLayout->addWidget(root);
    setCentralWidget(frame);

    // Logs directory.
    const QString logsDir = QCoreApplication::applicationDirPath() + "/logs";
    QDir dir;
    if (!dir.exists(logsDir))
        dir.mkpath(logsDir);

    controller = new SystemController(logsDir + "/", this);

    // Wiring -------------------------------------------------------------
    connect(input, &InputWindow::requestOutputPage, this, &MainWindow::goToOutput);
    connect(input, &InputWindow::requestOutputPage, output, &OutputWindow::onWorkflowReady);
    connect(input, &InputWindow::startRequested, this, &MainWindow::startTracking);

    connect(input, &InputWindow::reportRequested, this, [=](const Workflow &wf) {
        stack->setCurrentWidget(output);
        output->showReportForWorkflow(wf);
    });

    connect(input, &InputWindow::sectionChanged, this,
            [=](const QString &title, const QString &subtitle) {
                header->setTitle(title);
                header->setSubtitle(subtitle);
            });

    connect(output, &OutputWindow::sectionChanged, this,
            [=](const QString &title, const QString &subtitle) {
                header->setTitle(title);
                header->setSubtitle(subtitle);
            });

    connect(output, &OutputWindow::workflowComplated, this, &MainWindow::stopTracking);

    connect(output, &OutputWindow::backToDashboardRequested, this, [=]() {
        stack->setCurrentWidget(input);
        input->showDashboard();
    });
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

void MainWindow::goToOutput(Workflow &workflow)
{
    Q_UNUSED(workflow);
    stack->setCurrentWidget(output);
}

void MainWindow::startTracking()
{
    controller->start();
}

void MainWindow::stopTracking()
{
    controller->stop();
}
