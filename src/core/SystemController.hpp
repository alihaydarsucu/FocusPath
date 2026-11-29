#pragma once

#include "FocusSource.h"
#include "WindowTracker.hpp"

#include <QObject>
#include <QString>
#include <QTimer>
#include <memory>

// Owns the focus backend and the per-session tracker, and samples focus on a
// timer while a session runs.
class SystemController : public QObject {
    Q_OBJECT

public:
    explicit SystemController(QObject *parent = nullptr);
    ~SystemController() override;

    bool isRunning() const;

    /// Starts logging focus segments to logPath. Returns false if the log
    /// cannot be opened; check trackingProblem() for backend issues.
    bool start(const QString &logPath);
    void stop();

    /// Empty when focus can be tracked; otherwise a user-facing explanation.
    QString trackingProblem() const;
    QString backendName() const;
    FocusInfo currentFocus() const;

private:
    std::unique_ptr<FocusSource> m_source;
    std::unique_ptr<WindowTracker> m_tracker;
    QTimer *m_timer;
};
