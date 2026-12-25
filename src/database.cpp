#include "database.hpp"

#include <sqlite3.h>
#include <iostream>
#include <memory>

namespace batui
{
    bool init_db()
    {
        sqlite3* raw_db = nullptr;

        int result = sqlite3_open("history.db", &raw_db);

        std::unique_ptr<sqlite3, decltype(&sqlite3_close)>db{raw_db, sqlite3_close};

        if (result != SQLITE_OK)
        {
            std::cerr << "Failed to open database :/\n";
            return false;
        }

        const char* schema = R"(
            CREATE TABLE IF NOT EXISTS hourly_stats (
                hour_start INTEGER PRIMARY KEY,
                discharged_percent REAL NOT NULL DEFAULT 0,
                discharged_wh REAL NOT NULL DEFAULT 0,
                discharge_sec INTEGER NOT NULL DEFAULT 0,
                observed_sec INTEGER NOT NULL DEFAULT 0,
                screen_sec INTEGER
                );
                
                CREATE TABLE IF NOT EXISTS app_usage (
                    date TEXT NOT NULL,
                    app_name TEXT NOT NULL,
                    active_sec REAL NOT NULL DEFAULT 0,
                    
                    PRIMARY KEY (date, app_name)
                );
                
                CREATE TABLE IF NOT EXISTS battery_health (
                    date TEXT NOT NULL PRIMARY KEY,
                    full_charge_ah REAL NOT NULL,
                    design_charge_ah REAL NOT NULL,
                    cycle_count INTEGER
                );
                
                CREATE TABLE IF NOT EXISTS suspend_sessions (
                    start_time INTEGER PRIMARY KEY,
                    end_time INTEGER NOT NULL,
                    discharged_percent REAL,
                    discharged_wh REAL
                );
            )";

            if (sqlite3_exec(db.get(), schema, nullptr, nullptr, nullptr) != SQLITE_OK)
            {
                std::cerr << sqlite3_errmsg(db.get()) << '\n';
                return false;
            }

            return true;

    }

    bool add_hourly_stats(const HourlyStats& stats)
    {
        sqlite3* raw_db = nullptr;

        int result = sqlite3_open("history.db", &raw_db);

        std::unique_ptr<sqlite3, decltype(&sqlite3_close)>db{raw_db, sqlite3_close};

        if (result != SQLITE_OK)
        {
            std::cerr << "Failed to open databse :/\n";
            return false;
        }

        const char* query = R"(
            INSERT INTO hourly_stats (
            hour_start,
            discharged_percent,
            discharged_wh,
            discharge_sec,
            observed_sec
        )
        VALUES (?, ?, ?, ?, ?)

        ON CONFLICT(hour_start) DO UPDATE SET
            discharged_percent = 
                hourly_stats.discharged_percent
                + excluded.discharged_percent,

            discharged_wh =
                hourly_stats.discharged_wh
                + excluded.discharged_wh,

            discharge_sec =
                hourly_stats.discharge_sec
                + excluded.discharge_sec,
            
            observed_sec =
                hourly_stats.observed_sec
                + excluded.observed_sec;
        )";

        sqlite3_stmt* raw_stmt = nullptr;

        result = sqlite3_prepare_v2(
            db.get(),
            query,
            -1,
            &raw_stmt,
            nullptr
        
        );

        std::unique_ptr<
            sqlite3_stmt,
            decltype(&sqlite3_finalize)
        > stmt{raw_stmt, sqlite3_finalize};

        if (result != SQLITE_OK)
        {
            std::cerr << sqlite3_errmsg(db.get()) << '\n';
            return false;
        }

        if (sqlite3_bind_int64(
                stmt.get(), 1, stats.hour_start) != SQLITE_OK ||
            sqlite3_bind_double(
                stmt.get(), 2, stats.discharged_percent) != SQLITE_OK ||
            sqlite3_bind_double(
                stmt.get(), 3, stats.discharged_wh) != SQLITE_OK ||
            sqlite3_bind_int(
                stmt.get(), 4, stats.discharge_sec) != SQLITE_OK ||
            sqlite3_bind_int(
                stmt.get(), 5, stats.observed_sec) != SQLITE_OK)
        {
            std::cerr << "Failed to bind stats :/\n";
            return false;
        }

        if (sqlite3_step(stmt.get()) != SQLITE_DONE)
        {
            std::cerr << sqlite3_errmsg(db.get()) << '\n';
            return false;
        }

        return true;
    }

    bool add_app_usage(const std::string& date,
        const std::string& app_name,
        double active_sec)
    {
        sqlite3* raw_db = nullptr;

        int result = sqlite3_open("history.db", &raw_db);

        std::unique_ptr<sqlite3, decltype(&sqlite3_close)>
            db{raw_db, sqlite3_close};

        if (result != SQLITE_OK)
        {
            std::cerr << "Failed to open database :/\n";
            return false;
        }

        sqlite3_busy_timeout(db.get(), 2000);
        
        const char* query = R"(
            INSERT INTO app_usage (
                date,
                app_name,
                active_sec
            )
            VALUES (?, ?, ?)
            
            ON CONFLICT(date, app_name) DO UPDATE SET
                active_sec =
                    app_usage.active_sec
                    + excluded.active_sec;
        )";

        sqlite3_stmt* raw_stmt = nullptr;

        result = sqlite3_prepare_v2(
            db.get(),
            query,
            -1,
            &raw_stmt,
            nullptr
        );

        std::unique_ptr<
            sqlite3_stmt,
            decltype(&sqlite3_finalize)
        > stmt{raw_stmt, sqlite3_finalize};

        if (result != SQLITE_OK)
        {
            std::cerr << sqlite3_errmsg(db.get()) << '\n';
            return false;
        }

        if (sqlite3_bind_text(stmt.get(), 1, date.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK ||
            sqlite3_bind_text(stmt.get(), 2, app_name.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK ||
            sqlite3_bind_double(stmt.get(), 3, active_sec) != SQLITE_OK)
        {
            std::cerr << "Failed to bind app usage :/\n";
            return false;
        }

        if (sqlite3_step(stmt.get()) != SQLITE_DONE)
        {
            std::cerr << sqlite3_errmsg(db.get()) << '\n';
            return false;
        }
        return true;
    }

}
