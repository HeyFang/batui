#pragma once

#include <filesystem>
#include <optional>

namespace batui
{
    std::optional<std::filesystem::path> find_battery();
}
