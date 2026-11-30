#include "AppUsageAnalyzer.hpp"

#include "AppCatalog.h"

AppUsageAnalyzer::AppUsageAnalyzer(const std::vector<WindowEvent> &events,
                                   const std::vector<std::string> &trackedApps)
    : events_(events), trackedApps_(trackedApps)
{
}

AppUsageAnalyzer::AppUsageResult AppUsageAnalyzer::analyze() const
{
    const AppMatcher matcher(trackedApps_);
    AppUsageResult r;
    for (const WindowEvent &e : events_) {
        if (e.isNeutral())
            continue;
        const bool allowed = matcher.matches(QString::fromStdString(e.appId),
                                             QString::fromStdString(e.windowClass),
                                             QString::fromStdString(e.appName));
        (allowed ? r.listedTime : r.unlistedTime) += e.durationMs;
    }
    const long long total = r.listedTime + r.unlistedTime;
    if (total > 0) {
        r.listedPercent = 100.0 * double(r.listedTime) / double(total);
        r.unlistedPercent = 100.0 - r.listedPercent;
    }
    return r;
}
