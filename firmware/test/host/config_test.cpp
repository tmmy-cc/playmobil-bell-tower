//
// Created by thomasstahl on 19.12.26.
//

#include <cstddef>
#include <cstdio>
#include <cstring>

#include <EEPROM.h>

#include "config.h"

EEPROMClass EEPROM;

namespace {

using namespace bell_tower;

// Settings layout of version 2, which ended with the alarms.
struct ConfigV2 {
    uint32_t                                    magic;
    uint16_t                                    version;
    char                                        wifi_ssid[33];
    char                                        wifi_password[65];
    char                                        timezone[48];
    char                                        ntp_server[48];
    char                                        hostname[24];
    uint8_t                                     interval_min;
    uint8_t                                     start_hour;
    uint8_t                                     end_hour;
    uint8_t                                     weekdays;
    uint8_t                                     hour_strikes;
    uint8_t                                     hour_count;
    uint8_t                                     half_count;
    uint8_t                                     quarter_count;
    uint8_t                                     greeting_strikes;
    uint16_t                                    half_swing_ms;
    uint16_t                                    pulse_side_a_us;
    uint16_t                                    pulse_side_b_us;
    uint16_t                                    pulse_rest_us;
    std::array<QuietPeriod, quiet_period_count> quiet_periods;
    std::array<Alarm, alarm_count>              alarms;
    uint32_t                                    checksum;
};

int failures = 0;

void check(bool condition, char const* what) {
    if(!condition) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}

uint32_t fnv1a(uint8_t const* data, size_t size) {
    uint32_t hash = 2166136261u;
    for(size_t i = 0; i < size; ++i) {
        hash ^= data[i];
        hash *= 16777619u;
    }
    return hash;
}

ConfigV2 stored_v2() {
    ConfigV2 old{};
    old.magic   = 0xB311C0DE;
    old.version = 2;
    std::strcpy(old.wifi_ssid, "Netz");
    std::strcpy(old.wifi_password, "geheim-123");
    std::strcpy(old.timezone, "CET-1CEST,M3.5.0,M10.5.0/3");
    std::strcpy(old.ntp_server, "pool.ntp.org");
    std::strcpy(old.hostname, "bell-tower");
    old.interval_min    = 30;
    old.start_hour      = 9;
    old.end_hour        = 20;
    old.weekdays        = 0x3E;
    old.half_swing_ms   = 700;
    old.pulse_side_a_us = 600;
    old.pulse_side_b_us = 2400;
    old.pulse_rest_us   = 1490;
    old.alarms[1]       = Alarm{0x02, 6, 45, 12};
    old.checksum        = fnv1a(reinterpret_cast<uint8_t const*>(&old), offsetof(ConfigV2, checksum));
    return old;
}

void test_v2_settings_carry_over() {
    EEPROM.put(0, stored_v2());
    auto const loaded = load_config();
    check(loaded.has_value(), "version 2 settings load");
    if(!loaded) {
        return;
    }
    check(std::strcmp(loaded->wifi_ssid, "Netz") == 0, "wifi name kept");
    check(std::strcmp(loaded->wifi_password, "geheim-123") == 0, "wifi password kept");
    check(loaded->interval_min == 30 && loaded->start_hour == 9 && loaded->end_hour == 20, "schedule kept");
    check(loaded->half_swing_ms == 700 && loaded->pulse_rest_us == 1490, "swing kept");
    check(loaded->alarms[1].weekdays == 0x02 && loaded->alarms[1].hour == 6 && loaded->alarms[1].minute == 45,
          "alarm kept");
    check(loaded->alarms[1].bursts == 0, "old strike count becomes an endless alarm");
    check(loaded->rest_pause_ms == 300, "rest pause gets its default");
}

void test_damaged_v2_settings_are_dropped() {
    ConfigV2 old = stored_v2();
    old.checksum ^= 1;
    EEPROM.put(0, old);
    check(!load_config().has_value(), "damaged version 2 settings are dropped");
}

void test_v3_settings_carry_over() {
    // Version 3 has the current layout; its alarm byte held a strike count.
    Config config = default_config();
    std::strcpy(config.wifi_ssid, "Netz");
    config.rest_pause_ms = 450;
    config.alarms[0]     = Alarm{0x7F, 6, 30, 20};
    config.version       = 3;
    config.checksum      = fnv1a(reinterpret_cast<uint8_t const*>(&config), offsetof(Config, checksum));
    EEPROM.put(0, config);
    auto const loaded = load_config();
    check(loaded.has_value(), "version 3 settings load");
    if(!loaded) {
        return;
    }
    check(std::strcmp(loaded->wifi_ssid, "Netz") == 0 && loaded->rest_pause_ms == 450, "version 3 settings kept");
    check(loaded->alarms[0].hour == 6 && loaded->alarms[0].bursts == 0, "version 3 strike count becomes endless");
}

void test_round_trip() {
    Config config = default_config();
    std::strcpy(config.wifi_ssid, "Netz");
    config.rest_pause_ms    = 850;
    config.alarms[1].bursts = 7;
    save_config(config);
    auto const loaded = load_config();
    check(loaded.has_value() && loaded->rest_pause_ms == 850 && loaded->alarms[1].bursts == 7,
          "current settings round trip");
}

void test_limits() {
    Config config           = default_config();
    config.half_swing_ms    = 100;
    config.rest_pause_ms    = 9000;
    config.alarms[0].bursts = 200;
    sanitize(config);
    check(config.half_swing_ms == min_half_swing_ms, "swing time clamped to the servo's speed");
    check(config.rest_pause_ms == max_rest_pause_ms, "rest pause clamped");
    check(config.alarms[0].bursts == max_alarm_bursts, "alarm bursts clamped");
}

} // namespace

int main() {
    test_v2_settings_carry_over();
    test_damaged_v2_settings_are_dropped();
    test_v3_settings_carry_over();
    test_round_trip();
    test_limits();
    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
