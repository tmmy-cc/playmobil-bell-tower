//
// Created by thomasstahl on 17.12.26.
//

#include "config.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

#include <EEPROM.h>

namespace bell_tower {
namespace {

constexpr uint32_t config_magic   = 0xB311C0DE;
constexpr uint16_t config_version = 3;
// Version 2 ended with the alarms; its checksum sat where rest_pause_ms starts, rounded up to 4 bytes.
constexpr uint16_t v2_version = 2;
constexpr size_t   v2_checksum_offset =
    (offsetof(Config, rest_pause_ms) + alignof(uint32_t) - 1) / alignof(uint32_t) * alignof(uint32_t);
constexpr uint16_t default_rest_pause_ms = 300;
constexpr size_t   cycle_offset          = sizeof(Config);
constexpr size_t   storage_size          = sizeof(Config) + 4;

uint32_t fnv1a(uint8_t const* data, size_t size) {
    uint32_t hash = 2166136261u;
    for(size_t i = 0; i < size; ++i) {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

uint32_t checksum_of(Config const& config) {
    return fnv1a(reinterpret_cast<uint8_t const*>(&config), offsetof(Config, checksum));
}

template<size_t N>
void copy_text(char (&target)[N], char const* source) {
    std::strncpy(target, source, N - 1);
    target[N - 1] = '\0';
}

template<size_t N>
void terminate(char (&text)[N]) {
    text[N - 1] = '\0';
}

} // namespace

void begin_storage() {
    EEPROM.begin(storage_size);
}

Config default_config() {
    Config config{};
    config.magic   = config_magic;
    config.version = config_version;
    copy_text(config.timezone, "CET-1CEST,M3.5.0,M10.5.0/3");
    copy_text(config.ntp_server, "pool.ntp.org");
    copy_text(config.hostname, "bell-tower");
    config.interval_min     = 60;
    config.start_hour       = 8;
    config.end_hour         = 21;
    config.weekdays         = 0x7F;
    config.hour_strikes     = HourStrikes::HourOfDay;
    config.hour_count       = 3;
    config.half_count       = 1;
    config.quarter_count    = 0;
    config.greeting_strikes = 3;
    for(auto& period : config.quiet_periods) {
        period = QuietPeriod{0, 12, 30, 14, 30};
    }
    for(auto& alarm : config.alarms) {
        alarm = Alarm{0, 7, 0, 20};
    }
    config.half_swing_ms   = 900;
    config.pulse_side_a_us = 550;
    config.pulse_side_b_us = 2450;
    config.pulse_rest_us   = 1500;
    config.rest_pause_ms   = default_rest_pause_ms;
    return config;
}

void sanitize(Config& config) {
    terminate(config.wifi_ssid);
    terminate(config.wifi_password);
    terminate(config.timezone);
    terminate(config.ntp_server);
    terminate(config.hostname);
    if(config.interval_min != 15 && config.interval_min != 30) {
        config.interval_min = 60;
    }
    config.start_hour %= 24;
    config.end_hour %= 24;
    config.weekdays &= 0x7F;
    if(config.hour_strikes != HourStrikes::HourOfDay) {
        config.hour_strikes = HourStrikes::Fixed;
    }
    config.hour_count       = std::min(config.hour_count, max_strikes);
    config.half_count       = std::min(config.half_count, max_strikes);
    config.quarter_count    = std::min(config.quarter_count, max_strikes);
    config.greeting_strikes = std::min(config.greeting_strikes, max_strikes);
    for(auto& period : config.quiet_periods) {
        period.weekdays &= 0x7F;
        period.start_hour %= 24;
        period.start_minute %= 60;
        period.end_hour %= 24;
        period.end_minute %= 60;
    }
    for(auto& alarm : config.alarms) {
        alarm.weekdays &= 0x7F;
        alarm.hour %= 24;
        alarm.minute %= 60;
        alarm.strikes = std::clamp<uint8_t>(alarm.strikes, 1, max_alarm_strikes);
    }
    config.half_swing_ms   = std::clamp<uint16_t>(config.half_swing_ms, min_half_swing_ms, max_half_swing_ms);
    config.rest_pause_ms   = std::min(config.rest_pause_ms, max_rest_pause_ms);
    config.pulse_side_a_us = std::clamp<uint16_t>(config.pulse_side_a_us, 400, 2600);
    config.pulse_side_b_us = std::clamp<uint16_t>(config.pulse_side_b_us, 400, 2600);
    config.pulse_rest_us   = std::clamp<uint16_t>(config.pulse_rest_us, 400, 2600);
    if(config.hostname[0] == '\0') {
        copy_text(config.hostname, "bell-tower");
    }
}

std::optional<Config> load_config() {
    Config config{};
    EEPROM.get(0, config);
    if(config.magic != config_magic) {
        return std::nullopt;
    }
    if(config.version == v2_version) {
        // Keeps version 2 settings; the next save writes them as version 3.
        uint32_t v2_checksum = 0;
        EEPROM.get(v2_checksum_offset, v2_checksum);
        if(v2_checksum != fnv1a(reinterpret_cast<uint8_t const*>(&config), v2_checksum_offset)) {
            return std::nullopt;
        }
        config.rest_pause_ms = default_rest_pause_ms;
    } else if(config.version != config_version || config.checksum != checksum_of(config)) {
        return std::nullopt;
    }
    sanitize(config);
    return config;
}

void save_config(Config& config) {
    config.magic    = config_magic;
    config.version  = config_version;
    config.checksum = checksum_of(config);
    EEPROM.put(0, config);
    EEPROM.commit();
}

void erase_config() {
    Config const blank{};
    EEPROM.put(0, blank);
    EEPROM.commit();
}

bool has_wifi(Config const& config) {
    return config.wifi_ssid[0] != '\0';
}

uint8_t bump_power_cycle_count() {
    uint8_t count = EEPROM.read(cycle_offset);
    count         = count > 10 ? 1 : count + 1;
    EEPROM.write(cycle_offset, count);
    EEPROM.commit();
    return count;
}

void clear_power_cycle_count() {
    if(EEPROM.read(cycle_offset) != 0) {
        EEPROM.write(cycle_offset, 0);
        EEPROM.commit();
    }
}

} // namespace bell_tower
