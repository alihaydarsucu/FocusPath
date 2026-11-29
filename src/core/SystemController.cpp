#include "SystemController.hpp"

#include <QDebug>

SystemController::SystemController(QObject *parent)
    : QObject(parent),
      m_source(FocusSource::create()),
      m_tracker(std::make_unique<WindowTracker>(*m_source)),
      m_timer(new QTimer(this))
{
    qInfo() << "[SystemController] Focus backend:" << m_source->name();
    connect(m_timer, &QTimer::timeout, this, [this]() { m_tracker->tick(); });
}

SystemController::~SystemController()
{
    stop();
}

bool SystemController::start(const QString &logPath)
{
    if (!m_tracker->begin(logPath))
        return false;
    // 250 ms: short focus flicks still count, and reading the cached focus is
    // cheap (the GNOME backend is push-based; X11 is one property read).
    m_timer->start(250);
    return true;
}

void SystemController::stop()
{
    m_timer->stop();
    m_tracker->end();
}

bool SystemController::isRunning() const
{
    return m_timer->isActive();
}

QString SystemController::trackingProblem() const
{
    return m_source->status() == FocusSource::Status::Ok ? QString() : m_source->problem();
}

QString SystemController::backendName() const
{
    return m_source->name();
}

FocusInfo SystemController::currentFocus() const
{
    return m_source->current();
}
