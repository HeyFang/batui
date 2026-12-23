#include "battery.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <exception>
#include <cmath>

namespace batui
{
    std::optional<std::filesystem::path> find_battery()
    {
        const std::filesystem::path directory{
            "/sys/class/power_supply"
        };

        std::error_code ec;

        std::filesystem::directory_iterator it{
            directory, ec
        };

        const std::filesystem::directory_iterator end;

        while (!ec && it != end)
        {
            std::ifstream file{
                it->path() / "type"
            };

            std::string type;

            if (std::getline(file, type) && type == "Battery")
            {
                return it->path();
            }

            it.increment(ec);
        }

        return std::nullopt;
    }

    std::optional<std::string> read_attribute(
        const std::filesystem::path& battery,
        const std::string& attribute
    )
    {
        std::ifstream file{battery / attribute};

        std::string value;

        if (std::getline(file, value))
        {
            return value;
        }

        return std::nullopt;
    }

    std::optional<double> read_number(
        const std::filesystem::path& battery,
        const std::string& attribute
    )
    {
        auto value = read_attribute(battery, attribute);

        if (!value)
            return std::nullopt;

        try
        {
            return std::stod(*value);
        }
        catch (const std::exception&)
        {
            return std::nullopt;
        }
    }

    std::optional<BatteryInfo> read_battery(
        const std::filesystem::path& battery
    )
    {
        auto percentage = read_number(battery, "capacity");
        auto voltage =read_number(battery, "voltage_now");
        auto current = read_number(battery, "current_now");

        auto charge_now = read_number(battery, "charge_now");
        auto charge_full = read_number(battery, "charge_full");
        auto charge_design = read_number(battery, "charge_full_design");

        if (!percentage || !voltage || !current ||
            !charge_now || !charge_full || !charge_design)
        {
            return std::nullopt;
        }

        if (*charge_design <= 0 || *charge_full <= 0)
            return std::nullopt;

        BatteryInfo info{};

        info.status = read_attribute(battery, "status").value_or("unknown :/");
        info.percentage = *percentage;

        info.voltage = *voltage / 1'000'000.0;
        info.current = *current / 1'000'000.0;

        info.charge_now = *charge_now / 1'000'000.0;
        info.charge_full = *charge_full / 1'000'000.0;
        info.charge_design = *charge_design / 1'000'000.0;

        info.power = info.voltage * std::abs(info.current);
        if (info.status == "Discharging")
        {
            info.power = -info.power;
        }

        info.health = (info.charge_full / info.charge_design) * 100.0;

        info.cycle_count = read_number(battery, "cycle_count");
        info.charge_limit = read_number(battery, "charge_control_end_threshold");

        if (info.status == "Discharging" && std::abs(info.current) > 0)
        {
            info.runtime = info.charge_now / std::abs(info.current);
        }

        return info;
    }
}

