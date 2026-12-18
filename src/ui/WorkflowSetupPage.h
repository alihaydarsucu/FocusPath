#ifndef WORKFLOWSETUPPAGE_H
#define WORKFLOWSETUPPAGE_H

#include "Workflow.h"
#include "CustomSlider.h"
#include <QWidget>
#include <QStackedWidget>
#include <QSlider>
#include <QHash>
#include <QIcon>
#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QString>
#include <QMap>

class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QEvent;

class WorkflowSetupPage : public QWidget
{
    Q_OBJECT

public:
    /// Sets up a session, or with templateEditor creates/edits a template.
    explicit WorkflowSetupPage(QWidget *parent = nullptr, bool templateEditor = false);
    /// Fills the form; saving then overwrites this template.
    void loadTemplateWorkflow(const Workflow &workflow);

signals:
    void startWorkflow(Workflow &workflow);
    void backToDashboard();
    void templateSaved();

private:
    // UI Components
    QStackedWidget *stacked;
    
    // App Setup Page (Page 0)
    QLineEdit *appSearchInput;
    QListWidget *suggestionsListWidget;
    QListWidget *selectedAppsListWidget;
    
    // Duration Setup Page (Page 1)
    QLineEdit *workflowNameInput;
    class QCheckBox *templateCheckbox = nullptr;
    CustomSlider *durationSlider;
    QLabel *timeLabel;
    QLabel *selectedEmojiLabel;
    class QCheckBox *pomodoroCheckbox = nullptr;
    CustomSlider *breakSlider = nullptr;
    QLabel *breakLabel = nullptr;
    QWidget *breakRow = nullptr;
    
    // Data
    const bool templateEditor;
    QString editedPath;       // template being edited; empty for a new one
    std::string editedDate;
    QLabel *headingLabel;
    QString selectedEmoji;
    QMap<QString, QString> appIconMap;
    QHash<QString, QIcon> appIcons;
    QHash<QString, QPushButton *> addButtons; // suggestions row buttons, by app name
    QStringList selectedApps;
    
    // UI Setup Methods
    void setupAppSetupPage();
    void setupDurationSetupPage();
    
    // Logic Methods
    void loadLinuxApps();
    void filterApps(const QString &searchText);
    void onAppAddClicked(const QString &appName);
    void onAppRemoveClicked(const QString &appName);
    void updateSelectedAppsList();
    void updateAddButtons();
    void updateDurationLabel(int totalMinutes);
    void createWorkflow(int totalMinutes, bool isFavorite);
    void onBackClicked();
    void onStartWorkflowClicked();
    void onEmojiButtonClicked();
    void updateEmojiDisplay();
};

#endif // WORKFLOWSETUPPAGE_H
