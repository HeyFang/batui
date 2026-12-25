#include "activity.hpp"
#include "database.hpp"

#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

#include <nlohmann/json.hpp>

namespace batui
{
    using json = nlohmann::json;
    using Clock = std::chrono::steady_clock;

    static std::string current_date()
    {
        const std::time_t now = std::time(nullptr);

        std::tm local{};
        localtime_r(&now, &local);

        std::ostringstream date;
        date << std::put_time(&local, "%Y-%m-%d");

        return date.str();
    }

    static bool is_on_screen(const json& client)
    {
        if (!client.value("is_visible", false) ||
            client.value("is_minimized", false))
        {
            return false;
        }

        const int x = client.value("x", 0);
        const int y = client.value("y", 0);

        const int width = client.value("width", 0);
        const int height = client.value("height", 0);

        if (width <= 0 || height <= 0)
            return false;

        return x < 1920 &&
               x + width > 0 &&
               y < 1080 &&
               y + height > 0;
    }

    int run_activity_tracker()
    {
        if (!init_db())
            return 1;

        auto close_pipe = [](FILE* file)
        {
            if (file)
                pclose(file);
        };

        std::unique_ptr<FILE, decltype(close_pipe)> pipe{
            popen("mmsg watch all-clients", "r"),
            close_pipe
        };

        if (!pipe)
        {
            std::cerr << "Failed to open Mango IPC stream.\n";
            return 1;
        }

        std::unordered_map<
            std::string,
            Clock::time_point
        > active_apps;

        char buffer[4096];
        std::string line;

        std::cout << "Activity tracker started :D\n"
                  << std::flush;

        while (fgets(buffer, sizeof(buffer), pipe.get()))
        {
            line += buffer;

            if (line.empty() || line.back() != '\n')
                continue;

            auto event = json::parse(line, nullptr, false);
            line.clear();

            if (event.is_discarded() ||
                !event.is_object() ||
                !event.contains("clients") ||
                !event["clients"].is_array())
            {
                continue;
            }

            std::unordered_set<std::string> visible_apps;

            for (const auto& client : event["clients"])
            {
                if (!client.is_object())
                    continue;

                if (!client.contains("appid") ||
                    !client["appid"].is_string())
                {
                    continue;
                }

                if (is_on_screen(client))
                {
                    const auto app =
                        client["appid"].get<std::string>();

                    if (!app.empty())
                        visible_apps.insert(app);
                }
            }

            const auto now = Clock::now();

            // Finish sessions for apps no longer visible.
            for (auto it = active_apps.begin();
                 it != active_apps.end();)
            {
                if (!visible_apps.contains(it->first))
                {
                    const double elapsed =
                        std::chrono::duration<double>(
                            now - it->second
                        ).count();

                    if (!add_app_usage(
                            current_date(),
                            it->first,
                            elapsed))
                    {
                        std::cerr
                            << "Failed to save app usage.\n";
                    }

                    std::cout << it->first
                              << " on-screen for "
                              << elapsed << " sec\n";

                    it = active_apps.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            // Start sessions for newly visible apps.
            for (const auto& app : visible_apps)
            {
                if (!active_apps.contains(app))
                {
                    active_apps.emplace(app, now);

                    std::cout << "On-screen: "
                              << app << '\n';
                }
            }

            std::cout << std::flush;
        }

        std::cerr << "Mango IPC stream closed.\n";

        return 1;
    }
}