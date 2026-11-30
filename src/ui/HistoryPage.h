#ifndef HISTORYPAGE_H
#define HISTORYPAGE_H

#include <QShowEvent>
#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QScrollArea>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QVector>
#include <QHash>
#include <QDate>
#include <memory>
#include "Workflow.h"

class FocusHeatmap;
class PeriodNavigator;
struct SessionSegment;

class HistoryPage : public QWidget
{
    Q_OBJECT

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    // Sessions and templates change while the app runs; reload when shown.
    void showEvent(QShowEvent *event) override { QWidget::showEvent(event); refreshHistory(); }

public:
    explicit HistoryPage(QWidget *parent = nullptr);
    void refreshHistory();

signals:
    void startWorkflow(Workflow &workflow);
    void viewReportRequested(const Workflow &workflow);

private slots:
    void onSearchTextChanged(const QString &text);
    void onDateFilterChanged(int index);
    void onSessionClicked(const Workflow &workflow);
    void onDeleteSessionRequested(const Workflow &workflow);
    void onClearHistoryRequested();

private:
    void setupUI();
    void loadWorkflowHistory();
    void displayWeeklyOverview();
    void displaySessionsList();
    void filterAndDisplaySessions();
    void calculateWeeklyStats();
    void removeSessionFiles(const Workflow &workflow);
    
    // Helper functions
    long long getTotalFocusTime() const;
    int calculateAverageEfficiency() const;
    double getEfficiencyForWorkflow(const Workflow &workflow) const;

    // UI Components - Header
    QLineEdit *searchBox;
    QComboBox *dateFilterCombo;
    QPushButton *historyMenuButton{};
    
    // UI Components - Weekly Overview
    QLabel *totalFocusTimeLabel{};
    PeriodNavigator *weekNav{};
    FocusHeatmap *heatmap{};
    
    // UI Components - Sessions List
    QScrollArea *scrollArea;
    QWidget *sessionsContainer;
    QGridLayout *sessionsLayout;
    
    // Data
    QVector<Workflow> allWorkflows;
    QVector<Workflow> filteredWorkflows;
    QHash<QString, QString> workflowFileMap;  // date -> absolute file path
    QHash<QString, QVector<SessionSegment>> segmentCache; // log path -> parsed segments
    
    // Filter state
    QString currentSearchText;
    int currentDateFilter;  // 0=Last 7 Days, 1=Last 30 Days, 2=All
    
    // Weekly stats
    long long totalFocusTimeMs;
    int averageEfficiency;

    // Keep an owned copy when starting a workflow from history to avoid dangling refs
    std::unique_ptr<Workflow> activeWorkflowFromHistory;
};

#endif // HISTORYPAGE_H
