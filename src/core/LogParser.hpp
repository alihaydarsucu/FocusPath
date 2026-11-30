#ifndef LOG_PARSER_HPP
#define LOG_PARSER_HPP

#include <ctime>
#include <string>
#include <unordered_map>
#include <vector>

struct WindowEvent {
    unsigned long windowId = 0;
    std::string windowClass;
    std::string windowTitle;
    std::string appId;     // empty in logs written before 0.2
    std::string appName;   // display label used in charts
    long long durationMs = 0;
    std::time_t endedAt = 0;

    /// Nothing was focused (overview, lock screen, no window).
    bool isAway() const { return windowClass.empty() && appId.empty() && windowTitle.empty(); }
    /// FocusPath's own window: checking the timer is neither focus nor distraction.
    bool isSelf() const;
    /// Excluded from focus/distraction accounting.
    bool isNeutral() const { return isAway() || isSelf(); }
};

class LogParser {
public:
    explicit LogParser(const std::string &file);

    /// Total focused time per app label (away time excluded).
    const std::unordered_map<std::string, long long> &totalsByApp() const { return totals; }
    const std::vector<WindowEvent> &events() const { return eventLog; }
    long long awayMs() const { return away; }
    int skippedLines() const { return skipped; }

private:
    void parseFile(const std::string &file);

    std::vector<WindowEvent> eventLog;
    std::unordered_map<std::string, long long> totals;
    long long away = 0;
    int skipped = 0;
};

#endif // LOG_PARSER_HPP
