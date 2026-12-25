#include <iostream>
#include <iomanip>
#include <string_view>

#include "battery.hpp"
#include "database.hpp"
#include "collector.hpp"
#include "activity.hpp"

int main(int argc, char* argv[])
{
    if (argc > 1 && std::string_view{argv[1]} == "--db-test")
    {
        if (!batui::init_db())
            return 1;

        batui::HourlyStats stats{};

        stats.hour_start = 1'800'000'000;
        stats.discharged_percent = 1.2;
        stats.discharged_wh = 0.58;
        stats.discharge_sec = 300;
        stats.observed_sec = 300;

        if (!batui::add_hourly_stats(stats))
            return 1;

        std::cout << "test stats saved :D\n";

        return 0;
    }

    if (argc > 1 && std::string_view{argv[1]} == "--collect")
    {
        return batui::run_collector();
    }

    if (argc > 1 && std::string_view{argv[1]} == "--activity")
    {
        return batui::run_activity_tracker();
    }

    const auto battery = batui::find_battery();
    if (!battery)
    {
        std::cerr << "No accessible battery found :/\n";
        return 1;
    }

    auto info = batui::read_battery(*battery);
    if (!info)
    {
        std::cerr << "Failed to read battery indo :/\n";
        return 1;
    }
    
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Battery: " << info->percentage << "%\n";
    std::cout << "Status: " << info->status << "\n";
    std::cout << "Power: " << std::showpos << info->power << std::noshowpos << " W\n";
    std::cout << "Voltage: " << info->voltage << " V\n";
    std::cout << "Current: " << info->current * 1000 << " mA\n";
    std::cout << "Health: " << info->health << "%\n";

    std::cout << "Full capacity: " << info->charge_full * 100 << " mAh\n";
    std::cout << "Design capacity: " << info->charge_design * 100 << " mAh\n";

    if (info->runtime)
    {
        int minutes = static_cast<int>(*info->runtime * 60);

        std::cout << "Time remaining: " << minutes / 60 << "h " << minutes % 60 << "m\n";
    }

    if (info->cycle_count)
    {
        std::cout << "Cycle count: " << static_cast<int>(*info->cycle_count) << '\n';
    }

    if (info->charge_limit)
    {
        std::cout << "Charge limit: " << *info->charge_limit << "%\n";
    }




    return 0;
}
