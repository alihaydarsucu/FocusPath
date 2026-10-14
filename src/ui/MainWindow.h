
#pragma once

#include "InputWindow.h"
#include "OutputWindow.h"
#include "Workflow.h"
#include <QMainWindow>
#include <QStackedWidget>
#include <QPoint>
#include "SystemController.hpp"

class InputWindow;
class OutputWindow;
class HeaderBar;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

public slots:
    void goToOutput(Workflow &workflow);
    void startTracking();
    void stopTracking();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    Qt::Edges edgesAt(const QPoint &pos) const;

    HeaderBar *header{};
    QWidget *frame{};
    QStackedWidget *stack;
    InputWindow *input;
    OutputWindow *output;
    SystemController* controller;
};
