
#pragma once

#include "InputWindow.h"
#include "OutputWindow.h"
#include "Workflow.h"
#include <QMainWindow>
#include <QStackedWidget>
#include <QDateTime>
#include <QPoint>
#include <memory>
#include "SystemController.hpp"

class InputWindow;
class OutputWindow;
class HeaderBar;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

public slots:
    /// Starts a new focus session from a plan, template or past session.
    void beginSession(const Workflow &plan);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    Qt::Edges edgesAt(const QPoint &pos) const;
    void finishSession(qint64 elapsedSeconds);
    void saveSession() const;

    HeaderBar *header{};
    QWidget *frame{};
    QStackedWidget *stack;
    InputWindow *input;
    OutputWindow *output;
    SystemController* controller;
    std::unique_ptr<Workflow> session; // the running (or last) session record
    QDateTime sessionStartedAt;
};
