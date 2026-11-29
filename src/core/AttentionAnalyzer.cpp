#include "AttentionAnalyzer.hpp"

#include "AppCatalog.h"

#include <algorithm>
#include <optional>

AttentionAnalyzer::AttentionAnalyzer(const std::vector<WindowEvent> &events,
                                     const std::vector<std::string> &trackedApps)
    : events_(events), trackedApps_(trackedApps)
{
}

AttentionAnalyzer::AttentionStats AttentionAnalyzer::analyze() const
{
    const AppMatcher matcher(trackedApps_);
    AttentionStats stats;

    std::optional<bool> inFocus; // state of the current streak
    long long streak = 0;

    auto closeStreak = [&]() {
        if (!inFocus)
            return;
        if (*inFocus) {
            stats.longestFocusMs = std::max(stats.longestFocusMs, streak);
        } else if (streak >= MIN_DISTRACTION_MS) {
            ++stats.distractionCount;
            stats.longestDistractionMs = std::max(stats.longestDistractionMs, streak);
        }
    };

    for (const WindowEvent &e : events_) {
        if (e.isNeutral())
            continue;
        const bool focus = matcher.matches(QString::fromStdString(e.appId),
                                           QString::fromStdString(e.windowClass),
                                           QString::fromStdString(e.appName));
        if (inFocus && *inFocus == focus) {
            streak += e.durationMs;
            continue;
        }
        closeStreak();
        inFocus = focus;
        streak = e.durationMs;
    }
    closeStreak();
    return stats;
}
