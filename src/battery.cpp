#include "battery.hpp"

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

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
}

