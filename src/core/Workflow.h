#ifndef WORKFLOW_H
#define WORKFLOW_H
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QFile>
#include <QString>
#include <string>
#include <vector>
#include <chrono>

class Workflow {
private:
    std::string name;
    std::vector<std::string> apps;
    long duration;
    bool isFavorite;
    std::string icon;
    std::string logFile;      // session log (file name inside AppPaths::logsDir())
    long elapsedSeconds = 0;  // how long the session actually ran
    bool pomodoro = false;    // work/break cycles until stopped
    QString filePath;         // file it was loaded from; empty when new
    int breakMinutes = 5;     // short break; every 4th break is 3x longer


    std::chrono::system_clock::time_point createdAt;


    std::string date;


    void setCurrentDateTime();

public:

    Workflow(long duration, bool isFavorite);


    Workflow(std::string name, long duration, bool isFavorite);

    void addApp(std::string appName);

    void print() const;

    std::string getName() const;
    std::string getDate() const;
    long getDuration() const;
    void setDuration(long minutes);
    bool getIsFavorite() const ;
    std::string getIcon() const;
    const std::vector<std::string>& getApps() const ;
    void setDate(const std::string &d);
    void setIcon(const std::string &iconValue);
    void setFavorite(bool favorite);
    std::string getLogFile() const;
    void setLogFile(const std::string &file);
    long getElapsedSeconds() const;
    void setElapsedSeconds(long seconds);
    bool getPomodoro() const;
    void setPomodoro(bool enabled);
    int getBreakMinutes() const;
    void setBreakMinutes(int minutes);
    /// Minutes the session really ran (sessions can end early), else the plan.
    long sessionMinutes() const;
    /// Turns this plan/template into a new session record starting now.
    void restampAsNewSession();
    /// File-system safe form of the date, e.g. "2026-11-29_03-15-42".
    std::string fileStamp() const;
    QString getFilePath() const { return filePath; }
    /// False when the file could not be written; an existing file is then kept.
    static bool saveWorkflowToFile(const Workflow &wf, const QString &filePath);
    static Workflow loadWorkflowFromFile(const QString &filePath);


};

#endif
