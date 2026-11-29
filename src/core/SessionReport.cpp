#include "SessionReport.h"

#include "AppCatalog.h"
#include "EfficiencyMeter.hpp"

#include <QHash>

#include <algorithm>

SessionReport SessionReport::fromLog(const QString &logFile, const std::vector<std::string> &allowedApps)
{
    EfficiencyMeter meter(logFile.toStdString(), allowedApps);
    meter.analyze();

    SessionReport r;
    r.logFile = logFile;
    r.usage = meter.appUsage();
    r.attention = meter.attention();

    const AppMatcher matcher(allowedApps);
    QHash<QString, int> appIndex;

    for (const WindowEvent &e : meter.events()) {
        SessionSegment seg;
        seg.ms = e.durationMs;
        seg.title = QString::fromStdString(e.windowTitle);
        if (e.isNeutral()) {
            seg.kind = SessionSegment::Away;
            seg.app = e.isSelf() ? QStringLiteral("FocusPath") : QString();
            r.awayMs += e.durationMs;
        } else {
            seg.app = QString::fromStdString(e.appName);
            const bool allowed = matcher.matches(QString::fromStdString(e.appId),
                                                 QString::fromStdString(e.windowClass),
                                                 seg.app);
            seg.kind = allowed ? SessionSegment::OnTask : SessionSegment::OffTask;

            auto it = appIndex.find(seg.app);
            if (it == appIndex.end()) {
                it = appIndex.insert(seg.app, r.apps.size());
                r.apps.push_back({seg.app, 0, allowed});
            }
            r.apps[*it].ms += e.durationMs;
        }
        r.trackedMs += e.durationMs;

        // Title changes inside one app become one block on the timeline.
        if (!r.segments.isEmpty() && r.segments.last().kind == seg.kind
            && r.segments.last().app == seg.app) {
            r.segments.last().ms += seg.ms;
            r.segments.last().title = seg.title;
        } else {
            r.segments.push_back(seg);
        }
    }

    std::sort(r.apps.begin(), r.apps.end(),
              [](const AppTotal &a, const AppTotal &b) { return a.ms > b.ms; });
    return r;
}
