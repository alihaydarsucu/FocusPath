#ifndef ATTENTION_ANALYZER_HPP
#define ATTENTION_ANALYZER_HPP

#include "LogParser.hpp"

#include <string>
#include <vector>

// Focus/distraction streaks. Away time (no focused window) neither extends
// nor breaks a streak.
class AttentionAnalyzer {
public:
    struct AttentionStats {
        int distractionCount = 0;
        long long longestDistractionMs = 0;
        long long longestFocusMs = 0;
    };

    AttentionAnalyzer(const std::vector<WindowEvent> &events,
                      const std::vector<std::string> &trackedApps);

    AttentionStats analyze() const;

    /// Brief glances elsewhere shorter than this are not counted as distractions.
    static constexpr long long MIN_DISTRACTION_MS = 5000;

private:
    const std::vector<WindowEvent> &events_;
    const std::vector<std::string> &trackedApps_;
};

#endif // ATTENTION_ANALYZER_HPP
