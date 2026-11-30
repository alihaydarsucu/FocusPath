#ifndef APP_USAGE_ANALYZER_HPP
#define APP_USAGE_ANALYZER_HPP

#include "LogParser.hpp"

#include <string>
#include <vector>

// Splits focused time into "in allowed apps" and "elsewhere".
class AppUsageAnalyzer {
public:
    struct AppUsageResult {
        long long listedTime = 0;
        long long unlistedTime = 0;
        double listedPercent = 0.0;
        double unlistedPercent = 0.0;
    };

    AppUsageAnalyzer(const std::vector<WindowEvent> &events,
                     const std::vector<std::string> &trackedApps);

    AppUsageResult analyze() const;

private:
    const std::vector<WindowEvent> &events_;
    const std::vector<std::string> &trackedApps_;
};

#endif // APP_USAGE_ANALYZER_HPP
