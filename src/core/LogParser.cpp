#include "LogParser.hpp"

#include "AppCatalog.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

using json = nlohmann::json;

namespace {
template <typename T>
T value(const json &j, const char *key, T fallback)
{
    const auto it = j.find(key);
    if (it == j.end() || it->is_null())
        return fallback;
    try {
        return it->get<T>();
    } catch (const json::exception &) {
        return fallback;
    }
}
} // namespace

bool WindowEvent::isSelf() const
{
    auto eq = [](const std::string &a, const char *b) {
        return QString::fromStdString(a).compare(QLatin1String(b), Qt::CaseInsensitive) == 0;
    };
    return eq(windowClass, "focuspath") || eq(appName, "FocusPath");
}

LogParser::LogParser(const std::string &file)
{
    parseFile(file);
}

void LogParser::parseFile(const std::string &filename)
{
    std::ifstream file(filename);
    if (!file)
        throw std::runtime_error("Cannot open log file: " + filename);

    const AppCatalog &catalog = AppCatalog::instance();
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty())
            continue;

        // One corrupt line (e.g. power loss mid-write) must not lose the session.
        const json j = json::parse(line, nullptr, /*allow_exceptions=*/false);
        if (j.is_discarded() || !j.is_object() || !j.contains("duration_ms")) {
            ++skipped;
            continue;
        }

        WindowEvent e;
        e.windowId    = value<unsigned long>(j, "window_id", 0);
        e.windowClass = value<std::string>(j, "window_class", "");
        e.windowTitle = value<std::string>(j, "window_title", "");
        e.appId       = value<std::string>(j, "app_id", "");
        e.appName     = value<std::string>(j, "app_name", "");
        e.durationMs  = value<long long>(j, "duration_ms", 0);
        e.endedAt     = value<std::time_t>(j, "ended_at", 0);
        if (e.durationMs <= 0)
            continue;

        if (e.windowClass == "unknown" && e.appId.empty())
            e.windowClass.clear(); // legacy X11 placeholder for "no window"

        // FocusPath 0.3.0 logged Steam's window under its helper program.
        if (e.appId == "steamwebhelper.exe") {
            e.appId = "steam.exe";
            e.windowClass = "steam";
            e.appName = "Steam";
        }

        if (e.isAway()) {
            away += e.durationMs;
        } else {
            if (e.appName.empty())
                e.appName = catalog.displayName(QString::fromStdString(e.appId),
                                                QString::fromStdString(e.windowClass))
                                .toStdString();
            totals[e.appName] += e.durationMs;
        }
        eventLog.push_back(std::move(e));
    }
}
