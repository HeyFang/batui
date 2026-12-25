#include "activity.hpp"
#include "database.hpp"

#include <cstdio>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <sstream>
#include <chrono>

#include <nlohmann/json.hpp>

namespace batui
{
    using json = nlohmann::json;

    static std::string current_date()
    {
        const std::time_t now = std::time(nullptr);

        std::tm local{};
        localtime_r(&now, &local);

        std::ostringstream date;

        date << std::put_time(&local, "%Y-%m-%d");

        return date.str();
    }

    int run_activity_tracker()
    {
        if (!init_db())
        {
            return 1;
        }

        auto close_pipe = [](FILE* file)
        {
            if (file)
            {
                pclose(file);
            }
        };

        std::unique_ptr<FILE, decltype(close_pipe)> pipe{
            popen("mmsg watch focusing-client", "r"),
            close_pipe
        };

        if (!pipe)
        {
            std::cerr << "Failed to open mango ipc stream.\n";
            return 1;
        }

        std::string previous_app;

        auto start = std::chrono::steady_clock::now();

        char buffer[4096];
        std::string line;

        std::cout << "Activity tracker started :D\n" << std::flush;

        while (fgets(buffer, sizeof(buffer), pipe.get()))
        {
            line += buffer;

            if (line.back() != '\n')
                continue;

            auto event = json::parse(line, nullptr, false);
            line.clear();

            if (event.is_discarded() || !event.is_object())
                continue;

            std::string current_app;

            if (event.contains("appid") &&
                event["appid"].is_string() &&
                event.value("is_visible", false) &&
                event.value("is_focused", false))
            {
                current_app = event["appid"].get<std::string>();
            }

            if (current_app == previous_app)
                continue;

            auto now = std::chrono::steady_clock::now();

            const double elapsed = std::chrono::duration<double>(now - start).count();

            if (!previous_app.empty())
            {
                if (!add_app_usage(current_date(), previous_app, elapsed))
                {
                    std::cerr << "Failed to save app usage :/\n";
                }
                else
                {
                    std::cout << previous_app << " used for "
                              << elapsed << " sec\n";
                }
            }

            previous_app = current_app;
            start = now;

            if (!current_app.empty())
            {
                std::cout << "Focused: " << current_app << '\n';
            }
            else
            {
                std::cout << "No focused application\n";
            }

            std::cout << std::flush;
        }

        std::cerr << "Mango IPC stream closed \n";

        return 1;
    }
}
