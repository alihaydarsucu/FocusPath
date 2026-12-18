#include "Workflow.h"
#include <ctime>
#include <iostream>
#include <QSaveFile>

void Workflow::setCurrentDateTime()
{
    createdAt = std::chrono::system_clock::now();

    std::time_t time = std::chrono::system_clock::to_time_t(createdAt);
    std::tm* localTime = std::localtime(&time);

    char buffer[30];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", localTime);

    date = buffer;


    if (name.empty()) {
        name = date;
    }
}


Workflow::Workflow(long duration, bool isFavorite)
    : name(""), duration(duration), isFavorite(isFavorite), icon("")
{
    setCurrentDateTime();
}


Workflow::Workflow(std::string name, long duration, bool isFavorite)
    : name(std::move(name)), duration(duration), isFavorite(isFavorite), icon("")
{
    setCurrentDateTime();
}

void Workflow::addApp(std::string appName)
{
    apps.push_back(appName);
}

const std::vector<std::string>& Workflow::getApps() const {
    return apps;
}

std::string Workflow::getDate() const
{
    return date;
}

std::string Workflow::getName() const
{
    return name;
}

bool Workflow::getIsFavorite() const {
    return isFavorite;
}

std::string Workflow::getIcon() const {
    return icon;
}

long Workflow::getDuration() const
{
    return duration;
}

void Workflow::setDuration(long minutes) {
    duration = minutes;
}

void Workflow::setDate(const std::string &d) {
    date = d;
}

void Workflow::setIcon(const std::string &iconValue) {
    icon = iconValue;
}

void Workflow::setFavorite(bool favorite) {
    isFavorite = favorite;
}

std::string Workflow::getLogFile() const {
    return logFile;
}

void Workflow::setLogFile(const std::string &file) {
    logFile = file;
}

long Workflow::getElapsedSeconds() const {
    return elapsedSeconds;
}

void Workflow::setElapsedSeconds(long seconds) {
    elapsedSeconds = seconds;
}

bool Workflow::getPomodoro() const {
    return pomodoro;
}

void Workflow::setPomodoro(bool enabled) {
    pomodoro = enabled;
}

int Workflow::getBreakMinutes() const {
    return breakMinutes;
}

void Workflow::setBreakMinutes(int minutes) {
    breakMinutes = qMax(1, minutes);
}

long Workflow::sessionMinutes() const {
    return elapsedSeconds > 0 ? (elapsedSeconds + 30) / 60 : duration;
}

std::string Workflow::fileStamp() const {
    std::string s = date;
    for (char &ch : s) {
        if (ch == ' ') ch = '_';
        else if (ch == ':') ch = '-';
    }
    return s;
}

void Workflow::restampAsNewSession() {
    const std::string keepName = name;
    setCurrentDateTime();
    name = keepName.empty() ? date : keepName;
    isFavorite = false;
    elapsedSeconds = 0;
    logFile = "session_" + fileStamp() + ".jsonl";
}

void Workflow::print() const
{
    std::cout << name << std::endl;
    std::cout << duration << std::endl;
    std::cout << date << std::endl;
    std::cout << isFavorite << std::endl;
    for(auto app: apps){
        std::cout << app << std::endl;
    }
}
QJsonObject workflowToJson(const Workflow &wf) {
    QJsonObject obj;
    obj["name"] = QString::fromStdString(wf.getName());
    obj["duration"] = static_cast<qint64>(wf.getDuration());
    obj["isFavorite"] = wf.getIsFavorite();
    obj["date"] = QString::fromStdString(wf.getDate());
    if (!wf.getIcon().empty()) {
        obj["icon"] = QString::fromStdString(wf.getIcon());
    }
    if (!wf.getLogFile().empty()) {
        obj["log"] = QString::fromStdString(wf.getLogFile());
    }
    if (wf.getElapsedSeconds() > 0) {
        obj["elapsed"] = static_cast<qint64>(wf.getElapsedSeconds());
    }
    if (wf.getPomodoro()) {
        obj["pomodoro"] = true;
        obj["breakMinutes"] = wf.getBreakMinutes();
    }

    QJsonArray appsArray;
    for (const std::string &app : wf.getApps()) {
        appsArray.append(QString::fromStdString(app));
    }
    obj["apps"] = appsArray;

    return obj;
}

bool Workflow::saveWorkflowToFile(const Workflow &wf, const QString &filePath) {
    QJsonObject obj = workflowToJson(wf);
    QJsonDocument doc(obj);

    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qDebug() << "Failed to open file for writing:" << filePath;
        qDebug() << "Error:" << file.errorString();
        return false;
    }

    file.write(doc.toJson());
    if (!file.commit()) {
        qDebug() << "Failed to write" << filePath << file.errorString();
        return false;
    }

    qDebug() << "Workflow saved to:" << filePath;
    return true;
}

Workflow Workflow::loadWorkflowFromFile(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error("Dosya açılamadı!");

    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    file.close();

    if (!doc.isObject()) throw std::runtime_error("Geçersiz JSON formatı!");

    QJsonObject obj = doc.object();

    std::string name = obj["name"].toString().toStdString();
    long duration = obj["duration"].toVariant().toLongLong();
    bool isFavorite = obj["isFavorite"].toBool();
    std::string date = obj["date"].toString().toStdString();
    std::string iconValue = obj.contains("icon") ? obj["icon"].toString().toStdString() : "";

    Workflow wf(name, duration, isFavorite);
    wf.filePath = filePath;
    wf.setDate(date);
    wf.setIcon(iconValue);
    wf.setLogFile(obj.value("log").toString().toStdString());
    wf.setElapsedSeconds(static_cast<long>(obj.value("elapsed").toVariant().toLongLong()));
    wf.setPomodoro(obj.value("pomodoro").toBool(false));
    wf.setBreakMinutes(obj.value("breakMinutes").toInt(5));

    QJsonArray appsArray = obj["apps"].toArray();
    for (const auto &val : appsArray) {
        wf.addApp(val.toString().toStdString());
    }

    return wf;
}

