//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_CONFIG_H
#define BELL_TOWER_CONFIG_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace bell_tower {

constexpr size_t   quiet_period_count = 3;
constexpr size_t   alarm_count        = 2;
constexpr uint8_t  max_strikes        = 12;
constexpr uint8_t  max_alarm_strikes  = 60;
constexpr uint16_t min_half_swing_ms  = 300; ///< about the SG90's top speed for the 170 deg crank travel
constexpr uint16_t max_half_swing_ms  = 4000;
constexpr uint16_t max_rest_pause_ms  = 2000;

enum class HourStrikes : uint8_t { Fixed = 0, HourOfDay = 1 };

/// Time span in which the timer stays silent; it may cross midnight.
struct QuietPeriod {
    uint8_t weekdays; ///< days the period applies to, bit 0 Sunday; 0 disables it
    uint8_t start_hour;
    uint8_t start_minute;
    uint8_t end_hour;
    uint8_t end_minute;
};

/// Wake-up alarm; rings at its minute regardless of the timer window and the quiet periods.
struct Alarm {
    uint8_t weekdays; ///< bit 0 Sunday; 0 disables the alarm
    uint8_t hour;
    uint8_t minute;
    uint8_t strikes;
};

struct Config {
    uint32_t                                    magic;
    uint16_t                                    version;
    char                                        wifi_ssid[33];
    char                                        wifi_password[65];
    char                                        timezone[48]; ///< POSIX TZ string
    char                                        ntp_server[48];
    char                                        hostname[24];
    uint8_t                                     interval_min;  ///< 15, 30 or 60
    uint8_t                                     start_hour;    ///< first hour that rings
    uint8_t                                     end_hour;      ///< first silent hour; equal to start_hour rings all day
    uint8_t                                     weekdays;      ///< bit 0 Sunday ... bit 6 Saturday
    HourStrikes                                 hour_strikes;  ///< full hour: fixed count or hour of the day (1..12)
    uint8_t                                     hour_count;    ///< strikes at the full hour in Fixed mode
    uint8_t                                     half_count;    ///< strikes at :30
    uint8_t                                     quarter_count; ///< strikes at :15 and :45
    uint8_t                                     greeting_strikes; ///< strikes after switching on; 0 stays silent
    uint16_t                                    half_swing_ms;    ///< time for one swing from side to side
    uint16_t                                    pulse_side_a_us;
    uint16_t                                    pulse_side_b_us;
    uint16_t                                    pulse_rest_us; ///< servo pulse with the bell hanging straight
    std::array<QuietPeriod, quiet_period_count> quiet_periods;
    std::array<Alarm, alarm_count>              alarms;
    uint16_t                                    rest_pause_ms; ///< hold at rest after each strike
    uint32_t                                    checksum;
};

void begin_storage();

[[nodiscard]] Config default_config();

/// Clamps every field to the range the scheduler and the servo accept.
void sanitize(Config& config);

[[nodiscard]] std::optional<Config> load_config();
void                                save_config(Config& config);
void                                erase_config();

[[nodiscard]] bool has_wifi(Config const& config);

/// Counts power-ons that follow each other within a few seconds; five of them request a factory reset.
[[nodiscard]] uint8_t bump_power_cycle_count();
void                  clear_power_cycle_count();

} // namespace bell_tower

#endif
