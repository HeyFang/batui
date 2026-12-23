#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace batui
{
    struct BatteryInfo
    {
        std::string status;

        double percentage;
        double voltage;
        double current;
        double power;

        double charge_now;
        double charge_full;
        double charge_design;

        double health;

        std::optional<double> runtime;
        std::optional<double> cycle_count;
        std::optional<double> charge_limit;
    };


    std::optional<std::filesystem::path> find_battery();

    std::optional<std::string> read_attribute(
            const std::filesystem::path& battery,
            const std::string& attribute
    );

    std::optional<BatteryInfo> read_battery(
        const std::filesystem::path& battery
    );
    
}
