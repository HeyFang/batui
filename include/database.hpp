#pragma once

#include <cstdint>

namespace batui
{
    struct HourlyStats
    {
        std::int64_t hour_start{};

        double discharged_percent{};
        double discharged_wh{};

        int discharge_sec{};
        int observed_sec{};
    };

    bool init_db();


    bool add_hourly_stats(const HourlyStats& stats);
}