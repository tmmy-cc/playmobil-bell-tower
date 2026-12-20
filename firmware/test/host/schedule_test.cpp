//
// Created by thomasstahl on 17.12.26.
//

// Host test for the ring schedule: c++ -std=c++17 -I src test/host/schedule_test.cpp src/schedule.cpp

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "config.h"
#include "schedule.h"

namespace {

int failures = 0;

bell_tower::Config test_config() {
    bell_tower::Config config{};
    config.interval_min = 15;
    config.start_hour   = 8;
    config.end_hour     = 21;
    config.weekdays     = 0x7F;
    return config;
}

time_t local_time(int year, int month, int day, int hour, int minute, int second) {
    std::tm local{};
    local.tm_year  = year - 1900;
    local.tm_mon   = month - 1;
    local.tm_mday  = day;
    local.tm_hour  = hour;
    local.tm_min   = minute;
    local.tm_sec   = second;
    local.tm_isdst = -1;
    return mktime(&local);
}

// A timer slot rings `quarters` and, at the full hour, `hours`; an alarm has neither.
void expect_next(char const* name, bell_tower::Config const& config, time_t after, time_t expected_at, int quarters,
                 int hours, bell_tower::EventKind expected_kind = bell_tower::EventKind::Timer) {
    auto const event = bell_tower::next_event(config, after);
    if(!event || event->at != expected_at || event->chime.quarters != quarters || event->chime.hours != hours ||
       event->kind != expected_kind) {
        char got[32] = "none";
        if(event) {
            std::tm local{};
            localtime_r(&event->at, &local);
            strftime(got, sizeof(got), "%Y-%m-%d %H:%M", &local);
        }
        std::printf("FAIL %s: got %s / %d + %d\n", name, got, event ? event->chime.quarters : -1,
                    event ? event->chime.hours : -1);
        ++failures;
        return;
    }
    std::printf("ok   %s\n", name);
}

} // namespace

int main() {
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
    tzset();
    auto config = test_config();

    // Wednesday 16 Dec 2026.
    expect_next("quarter past", config, local_time(2026, 12, 16, 10, 7, 12), local_time(2026, 12, 16, 10, 15, 0), 1, 0);
    expect_next("half past", config, local_time(2026, 12, 16, 10, 15, 0), local_time(2026, 12, 16, 10, 30, 0), 2, 0);
    expect_next("quarter to", config, local_time(2026, 12, 16, 10, 30, 0), local_time(2026, 12, 16, 10, 45, 0), 3, 0);
    expect_next("full hour 14 -> 4 + 2", config, local_time(2026, 12, 16, 13, 50, 0),
                local_time(2026, 12, 16, 14, 0, 0), 4, 2);
    expect_next("noon -> 4 + 12", config, local_time(2026, 12, 16, 11, 59, 59), local_time(2026, 12, 16, 12, 0, 0), 4,
                12);
    expect_next("evening window ends", config, local_time(2026, 12, 16, 20, 50, 0), local_time(2026, 12, 17, 8, 0, 0),
                4, 8);

    config.interval_min = 60;
    expect_next("hourly skips the quarters", config, local_time(2026, 12, 16, 10, 0, 0),
                local_time(2026, 12, 16, 11, 0, 0), 4, 11);

    config.interval_min = 30;
    expect_next("half-hourly rings half past", config, local_time(2026, 12, 16, 10, 0, 0),
                local_time(2026, 12, 16, 10, 30, 0), 2, 0);

    config              = test_config();
    config.interval_min = 60;
    config.weekdays     = 1u << 0; // Sunday only
    expect_next("Sunday only", config, local_time(2026, 12, 16, 10, 0, 0), local_time(2026, 12, 20, 8, 0, 0), 4, 8);

    config              = test_config();
    config.interval_min = 30;
    config.start_hour   = 20;
    config.end_hour     = 6;
    expect_next("window across midnight", config, local_time(2026, 12, 16, 5, 40, 0),
                local_time(2026, 12, 16, 20, 0, 0), 4, 8);

    config = test_config();
    // 29 Mar 2026: clocks jump from 02:00 to 03:00; the window is 8..21, the first ring is 08:00 summer time.
    expect_next("DST start", config, local_time(2026, 3, 29, 1, 0, 0), local_time(2026, 3, 29, 8, 0, 0), 4, 8);

    // Quiet periods.
    config                  = test_config();
    config.quiet_periods[0] = bell_tower::QuietPeriod{0x7F, 12, 30, 14, 30};
    expect_next("nap time skipped", config, local_time(2026, 12, 16, 12, 20, 0), local_time(2026, 12, 16, 14, 30, 0), 2,
                0);
    config.quiet_periods[0].weekdays = 1u << 0; // Sundays only; Wednesday rings
    expect_next("nap time other day", config, local_time(2026, 12, 16, 12, 20, 0), local_time(2026, 12, 16, 12, 30, 0),
                2, 0);
    config                  = test_config();
    config.start_hour       = 0;
    config.end_hour         = 0;
    config.quiet_periods[1] = bell_tower::QuietPeriod{0x7F, 22, 0, 6, 0};
    expect_next("night across midnight", config, local_time(2026, 12, 16, 21, 50, 0), local_time(2026, 12, 17, 6, 0, 0),
                4, 6);

    // Wake-up alarms.
    config           = test_config();
    config.alarms[0] = bell_tower::Alarm{0x3E, 6, 45, 0}; // Monday..Friday
    expect_next("alarm before window", config, local_time(2026, 12, 16, 5, 0, 0), local_time(2026, 12, 16, 6, 45, 0), 0,
                0, bell_tower::EventKind::Alarm);
    config.alarms[0] = bell_tower::Alarm{0x7F, 8, 0, 0};
    expect_next("alarm replaces slot", config, local_time(2026, 12, 16, 7, 50, 0), local_time(2026, 12, 16, 8, 0, 0), 0,
                0, bell_tower::EventKind::Alarm);
    config.quiet_periods[0] = bell_tower::QuietPeriod{0x7F, 7, 0, 9, 0};
    expect_next("alarm in quiet time", config, local_time(2026, 12, 16, 7, 50, 0), local_time(2026, 12, 16, 8, 0, 0), 0,
                0, bell_tower::EventKind::Alarm);
    config.alarms[0]  = bell_tower::Alarm{0x7F, 8, 0, 5};
    auto const bursts = bell_tower::next_event(config, local_time(2026, 12, 16, 7, 50, 0));
    if(!bursts || bursts->bursts != 5) {
        std::printf("FAIL alarm bursts: got %d\n", bursts ? bursts->bursts : -1);
        ++failures;
    } else {
        std::printf("ok   alarm bursts\n");
    }
    config           = test_config();
    config.alarms[1] = bell_tower::Alarm{1u << 6, 7, 30, 0}; // Saturday
    config.weekdays  = 0;
    expect_next("Saturday alarm", config, local_time(2026, 12, 16, 10, 0, 0), local_time(2026, 12, 19, 7, 30, 0), 0, 0,
                bell_tower::EventKind::Alarm);

    config          = test_config();
    config.weekdays = 0;
    auto const none = bell_tower::next_event(config, local_time(2026, 12, 16, 10, 0, 0));
    if(none) {
        std::printf("FAIL no days: got an event\n");
        ++failures;
    } else {
        std::printf("ok   no days\n");
    }

    std::printf("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
