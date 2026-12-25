#include "collector.hpp"
#include "battery.hpp"
#include "database.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iostream>
#include <thread>

namespace batui
{
    using namespace std::chrono;

    static std::int64_t unix_time()
    {
        return duration_cast<seconds>(
                system_clock::now().time_since_epoch()
            ).count();
                
    }

    static std::int64_t get_hour_start(std::int64_t timestamp)
    {
        std::time_t time = static_cast<std::time_t>(timestamp);

        std::tm local{};
        localtime_r(&time, &local);

        return timestamp - local.tm_min * 60 - local.tm_sec;
    }

    static bool record_interval(
            const BatteryInfo& previous,
            const BatteryInfo& current,
            std::int64_t start,
            std::int64_t end
        )
    {
        const auto elapsed = end - start;

        if (elapsed <= 0 )
            return true;

        // skip intervals where the charging state changed
        if (previous.status != current.status)
            return true;

        // we only account for known battery states
        if (current.status != "Discharging" &&
            current.status != "Charging" &&
            current.status != "Full" &&
            current.status != "Not charging")
        {
            return true;
        }

        double consumed_percent = 0;
        double consumed_wh = 0;

        bool discharging = current.status == "Discharging";

        if (discharging)
        {
            const double charge_lost = std::max(
                    0.0,
                    previous.charge_now - current.charge_now
            );

            const double average_voltage = (previous.voltage + current.voltage) / 2.0;

            consumed_percent = charge_lost / previous.charge_full * 100.0;

            consumed_wh = charge_lost * average_voltage;
        }

        while (start < end)
        {
            const auto hour_start = get_hour_start(start);

            const auto segment_end = std::min(end, hour_start + 3600);

            const auto segment_sec = segment_end - start;

            const double fraction = static_cast<double>(segment_sec) / elapsed;

            HourlyStats stats{};
            
            stats.hour_start = hour_start;

            stats.discharged_percent = consumed_percent * fraction;

            stats.discharged_wh = consumed_wh * fraction;

            stats.observed_sec = static_cast<int>(segment_sec);

            stats.discharge_sec = discharging ? stats.observed_sec : 0;

            if (!add_hourly_stats(stats))
                return false;

            start = segment_end;
        }

        return true;
    }

    int run_collector()
    {
        if (!init_db())
            return 1;

        const auto battery = find_battery();

        if (!battery)
        {
            std::cerr << "Battery not found :/\n";
            return 1;
        }

        auto previous = read_battery(*battery);

        if (!previous)
        {
            std::cerr << "Failed to read battery :/\n";
            return 1;
        }

        auto previous_time = unix_time();
        auto previous_tick = steady_clock::now();

        std::cout << "batui collector started :D\n";
        std::cout << "Sampling every 60 sec.\n" << std::flush;

        while (true)
        {
            std::this_thread::sleep_for(seconds{60});

            auto current = read_battery(*battery);

            const auto current_time = unix_time();
            const auto current_tick = steady_clock::now();

            const auto elapsed = duration_cast<seconds>(current_tick - previous_tick).count();
            
            const auto wall_elapsed = current_time -previous_time;

            if (!current)
            {
                std::cerr << "Battery reading failed :/\n";

                previous.reset();
                continue;
            }

            // reject sus gaps n clock changes
            if (previous && elapsed > 0 && std::abs(wall_elapsed - elapsed) <= 2)
            {
                if (!record_interval(*previous, *current, previous_time, current_time))
                {
                    std::cerr << "database update failed :/\n";
                    return 1;
                }
            }
            else
            {
                std::cerr << "Resetting measurement baseline \n";
            }

            previous = current;
            previous_time = current_time;
            previous_tick = current_tick;

            std::cout << "Sample processed: "
                    << current->percentage << "% | "
                    << current->power << " W | "
                    << current->status << '\n'
                    << std::flush;
        }
    }

}
