// Headless end-to-end check of the tracking pipeline:
//   focus backend -> WindowTracker log -> LogParser -> analyzers.
//
//   focuspath_tracker_check <seconds> <allowed app>... [--log FILE]
//
// Records focus for <seconds> while you (or a script) switch windows, then
// prints a JSON summary. Exit code 2 means the backend is unavailable.
#include "EfficiencyMeter.hpp"
#include "SystemController.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include <cstdio>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QStringList args = app.arguments().mid(1);
    QString logPath = QDir::temp().filePath("focuspath_check.jsonl");
    const int logIdx = args.indexOf("--log");
    if (logIdx >= 0 && logIdx + 1 < args.size()) {
        logPath = args.at(logIdx + 1);
        args.remove(logIdx, 2);
    }
    if (args.isEmpty()) {
        std::fprintf(stderr, "usage: focuspath_tracker_check <seconds> <allowed app>... [--log FILE]\n");
        return 64;
    }
    const int seconds = args.takeFirst().toInt();
    std::vector<std::string> allowed;
    for (const QString &a : args)
        allowed.push_back(a.toStdString());

    QFile::remove(logPath);
    SystemController controller;
    // The GNOME backend learns the current focus asynchronously.
    QTimer::singleShot(300, &app, [&]() {
        const QString problem = controller.trackingProblem();
        if (!problem.isEmpty()) {
            std::fprintf(stderr, "backend %s unavailable: %s\n",
                         qPrintable(controller.backendName()), qPrintable(problem));
            app.exit(2);
            return;
        }
        controller.start(logPath);
        QTimer::singleShot(seconds * 1000, &app, [&]() {
            controller.stop();
            app.exit(0);
        });
    });
    const int rc = app.exec();
    if (rc != 0)
        return rc;

    EfficiencyMeter meter(logPath.toStdString(), allowed);
    meter.analyze();

    QJsonArray events;
    for (const WindowEvent &e : meter.events())
        events.append(QJsonObject{{"app", QString::fromStdString(e.appName)},
                                  {"app_id", QString::fromStdString(e.appId)},
                                  {"wm_class", QString::fromStdString(e.windowClass)},
                                  {"title", QString::fromStdString(e.windowTitle)},
                                  {"ms", qint64(e.durationMs)},
                                  {"away", e.isAway()}});
    const auto usage = meter.appUsage();
    const auto att = meter.attention();
    const QJsonObject out{
        {"backend", controller.backendName()},
        {"log", logPath},
        {"events", events},
        {"allowed_ms", qint64(usage.listedTime)},
        {"elsewhere_ms", qint64(usage.unlistedTime)},
        {"focus_percent", usage.listedPercent},
        {"distractions", att.distractionCount},
        {"longest_focus_ms", qint64(att.longestFocusMs)},
    };
    std::printf("%s\n", QJsonDocument(out).toJson().constData());
    return 0;
}
