//
// Created by thomasstahl on 17.12.26.
//

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/time.h>
#include <tuple>

#include <Arduino.h>
#include <ESP8266WiFi.h>

extern "C" {
#include <user_interface.h>
}

#include "bell_drive.h"
#include "config.h"
#include "schedule.h"
#include "web_ui.h"

namespace {

using bell_tower::BellEvent;
using bell_tower::Config;
namespace web = bell_tower::web;

constexpr uint32_t client_wait_ms        = 30'000;
constexpr uint32_t client_idle_ms        = 120'000;
constexpr uint32_t setup_retry_ms        = 300'000;
constexpr uint32_t wifi_timeout_ms       = 15'000;
constexpr uint32_t ntp_timeout_ms        = 10'000;
constexpr uint32_t power_cycle_window_ms = 4'000;
constexpr uint8_t  factory_reset_cycles  = 5;
constexpr time_t   valid_epoch           = 1'700'000'000;
constexpr time_t   wake_lead_s           = 60; // WiFi, NTP and the 30 s client window before a ring
constexpr float    sleep_drift_margin    = 0.015f;
constexpr time_t   due_window_s          = 600;
constexpr time_t   late_ring_tolerance_s = 120;
constexpr time_t   retry_sleep_s         = 15 * 60;
constexpr time_t   min_sleep_s           = 5;
constexpr uint32_t rtc_magic             = 0xB3110002;
constexpr float    min_rate              = 0.8f;
constexpr float    max_rate              = 1.2f;
constexpr float    rate_smoothing        = 0.3f;

// Survives deep sleep: when the last sleep started, how long it was meant to last, and how fast the sleep timer
// runs against real time (actual / requested).
struct RtcState {
    uint32_t magic;
    uint32_t sleep_start_epoch;
    uint32_t planned_s;
    float    rate;
};

RtcState rtc_state{rtc_magic, 0, 0, 1.0f};

void log_line(char const* format, ...) __attribute__((format(printf, 1, 2)));

// Serial log at 115200 baud, one tagged line per step of the wake cycle.
void log_line(char const* format, ...) {
    char    line[160];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    Serial.printf("[bell] %lu ms %s\n", static_cast<unsigned long>(millis()), line);
}

void load_rtc_state() {
    RtcState stored{};
    if(ESP.rtcUserMemoryRead(0, reinterpret_cast<uint32_t*>(&stored), sizeof(stored)) && stored.magic == rtc_magic &&
       stored.rate > min_rate && stored.rate < max_rate) {
        rtc_state = stored;
    }
}

void store_rtc_state() {
    ESP.rtcUserMemoryWrite(0, reinterpret_cast<uint32_t*>(&rtc_state), sizeof(rtc_state));
}

time_t boot_epoch_estimate(time_t now) {
    return now - static_cast<time_t>(millis() / 1000);
}

// Compares the sleep that just ended with the NTP clock and folds the result into the timer rate.
void learn_sleep_rate(time_t now) {
    if(rtc_state.planned_s < 60 || rtc_state.sleep_start_epoch == 0) {
        return;
    }
    float const actual   = static_cast<float>(boot_epoch_estimate(now) - rtc_state.sleep_start_epoch);
    float const measured = actual / (static_cast<float>(rtc_state.planned_s) / rtc_state.rate);
    if(measured > min_rate && measured < max_rate) {
        rtc_state.rate += rate_smoothing * (measured - rtc_state.rate);
    }
}

// Without NTP the clock continues from where the previous sleep should have ended.
bool restore_clock(Config const& config) {
    if(rtc_state.sleep_start_epoch == 0) {
        return false;
    }
    setenv("TZ", config.timezone, 1);
    tzset();
    timeval const restored{static_cast<time_t>(rtc_state.sleep_start_epoch + rtc_state.planned_s) +
                               static_cast<time_t>(millis() / 1000),
                           0};
    settimeofday(&restored, nullptr);
    return true;
}

bool connect_and_sync(Config const& config) {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.hostname(config.hostname);
    WiFi.begin(config.wifi_ssid, config.wifi_password);
    log_line("wifi: joining '%s' (password %u characters)", config.wifi_ssid,
             static_cast<unsigned>(std::strlen(config.wifi_password)));
    uint32_t const start = millis();
    while(WiFi.status() != WL_CONNECTED) {
        if(millis() - start > wifi_timeout_ms) {
            log_line("wifi: no connection, status %d", static_cast<int>(WiFi.status()));
            return false;
        }
        delay(50);
    }
    log_line("wifi: connected, ip %s, rssi %d dBm", WiFi.localIP().toString().c_str(), WiFi.RSSI());
    configTime(config.timezone, config.ntp_server);
    uint32_t const ntp_start = millis();
    while(time(nullptr) < valid_epoch) {
        if(millis() - ntp_start > ntp_timeout_ms) {
            log_line("ntp: no answer from %s", config.ntp_server);
            return false;
        }
        delay(50);
    }
    log_line("ntp: clock set");
    return true;
}

void wifi_off() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    WiFi.forceSleepBegin();
    delay(1);
}

[[noreturn]] void sleep_for(time_t now, time_t seconds) {
    auto const max_sleep_s      = static_cast<time_t>(ESP.deepSleepMax() / 1'000'000ULL * 95 / 100);
    seconds                     = std::clamp(seconds, min_sleep_s, max_sleep_s);
    rtc_state.sleep_start_epoch = static_cast<uint32_t>(now);
    rtc_state.planned_s         = static_cast<uint32_t>(seconds);
    store_rtc_state();
    log_line("sleep: %ld s", static_cast<long>(seconds));
    Serial.flush();
    // The timer runs at `rate`; asking for seconds / rate makes the real sleep last `seconds`.
    auto const requested_us = static_cast<uint64_t>(static_cast<float>(seconds) / rtc_state.rate * 1e6f);
    ESP.deepSleep(requested_us, WAKE_RF_DEFAULT);
    for(;;) {
        delay(1000);
    }
}

[[noreturn]] void sleep_until_before(BellEvent const& event, time_t now) {
    time_t const until  = event.at - now;
    time_t const margin = wake_lead_s + static_cast<time_t>(sleep_drift_margin * static_cast<float>(until));
    sleep_for(now, until - margin);
}

// After a wake from deep sleep a slot that passed moments ago still rings. After switching on nothing past rings: the
// greeting has just rung, and switching off is how an alarm is stopped.
[[noreturn]] void run_schedule(Config const& config, bool woke) {
    time_t after = time(nullptr) - (woke ? late_ring_tolerance_s : 0);
    for(;;) {
        time_t const now   = time(nullptr);
        auto const   event = bell_tower::next_event(config, after);
        if(!event) {
            sleep_for(now, retry_sleep_s * 12);
        }
        if(event->at - now > due_window_s) {
            sleep_until_before(*event, now);
        }
        while(time(nullptr) < event->at) {
            delay(100);
        }
        if(event->kind == bell_tower::EventKind::Alarm) {
            log_line("alarm: %u bursts (0 until switched off)", static_cast<unsigned>(event->bursts));
            bell_tower::ring_alarm(config, event->bursts);
        } else {
            log_line("ring: %u quarters, %u hours", static_cast<unsigned>(event->chime.quarters),
                     static_cast<unsigned>(event->chime.hours));
            bell_tower::ring_chime(config, event->chime.quarters, event->chime.hours);
        }
        after = event->at;
    }
}

// Switching on five times within a few seconds each erases the settings. The greeting rings inside that window, so
// switching off during the greeting still counts.
void greet_and_count_power_cycles(Config const& config) {
    if(bell_tower::bump_power_cycle_count() >= factory_reset_cycles) {
        bell_tower::clear_power_cycle_count();
        bell_tower::erase_config();
        ESP.restart();
    }
    bell_tower::ring(config, config.greeting_strikes);
    while(millis() < power_cycle_window_ms) {
        delay(50);
    }
    bell_tower::clear_power_cycle_count();
}

[[noreturn]] void run_first_setup(Config config) {
    std::ignore = web::serve(config, web::Mode::SetupPortal, 0, client_idle_ms);
    ESP.restart();
    for(;;) {
        delay(1000);
    }
}

} // namespace

void setup() {
    bell_tower::begin_drive();
    Serial.begin(115200);
    bell_tower::begin_storage();
    load_rtc_state();

    auto const loaded = bell_tower::load_config();
    bool const woke   = ESP.getResetInfoPtr()->reason == REASON_DEEP_SLEEP_AWAKE;
    log_line("boot: %s, settings %s", ESP.getResetReason().c_str(),
             !loaded ? "missing" : (bell_tower::has_wifi(*loaded) ? "loaded" : "without wifi"));
    if(!woke) {
        greet_and_count_power_cycles(loaded ? *loaded : bell_tower::default_config());
    }

    if(!loaded || !bell_tower::has_wifi(*loaded)) {
        log_line("web: setup portal until saved");
        run_first_setup(loaded ? *loaded : bell_tower::default_config());
    }
    Config config = *loaded;

    bool const synced = connect_and_sync(config);
    if(synced) {
        if(woke) {
            learn_sleep_rate(time(nullptr));
        }
        log_line("web: http://%s.local for %lu s", config.hostname, static_cast<unsigned long>(client_wait_ms / 1000));
        auto const outcome = web::serve(config, web::Mode::Station, client_wait_ms, client_idle_ms);
        log_line("web: closed (%s)", outcome == web::Outcome::NoClient     ? "no client"
                                     : outcome == web::Outcome::ClientDone ? "client done"
                                                                           : "restart");
        if(outcome == web::Outcome::RestartRequested) {
            ESP.restart();
        }
    } else if(!woke) {
        // A wrong password or a moved router: offer the setup portal for a while.
        log_line("web: setup portal for %lu s", static_cast<unsigned long>(setup_retry_ms / 1000));
        wifi_off();
        if(web::serve(config, web::Mode::SetupPortal, setup_retry_ms, client_idle_ms) ==
           web::Outcome::RestartRequested) {
            ESP.restart();
        }
    }
    wifi_off();

    if(!synced && !restore_clock(config)) {
        sleep_for(0, retry_sleep_s);
    }
    run_schedule(config, woke);
}

void loop() {}
