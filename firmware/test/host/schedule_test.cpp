//
// Created by thomasstahl on 17.12.26.
//

#include <cstdio>
#include <cstdlib>
#include <ctime>

#include <gtest/gtest.h>

#include "config.h"
#include "schedule.h"

namespace {

using bell_tower::Alarm;
using bell_tower::Config;
using bell_tower::EventKind;
using bell_tower::QuietPeriod;

Config test_config() {
    Config config{};
    config.interval_min = 15;
    config.start_hour   = 8;
    config.end_hour     = 21;
    config.weekdays     = 0x7F;
    return config;
}

class Schedule : public ::testing::Test {
  protected:
    void SetUp() override {
        setenv("TZ", bell_tower::local_time_zone, 1);
        tzset();
    }

    static time_t local_time(int year, int month, int day, int hour, int minute, int second = 0) {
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
    static ::testing::AssertionResult next_is(Config const& config, time_t after, time_t at, int quarters, int hours,
                                              EventKind kind = EventKind::Timer) {
        auto const event = bell_tower::next_event(config, after);
        if(event && event->at == at && event->chime.quarters == quarters && event->chime.hours == hours &&
           event->kind == kind) {
            return ::testing::AssertionSuccess();
        }
        char got[32] = "none";
        if(event) {
            std::tm local{};
            localtime_r(&event->at, &local);
            strftime(got, sizeof(got), "%Y-%m-%d %H:%M", &local);
        }
        return ::testing::AssertionFailure() << "got " << got << " / " << (event ? event->chime.quarters : -1) << " + "
                                             << (event ? event->chime.hours : -1);
    }

    Config config = test_config();
};

// Wednesday 16 Dec 2026.
TEST_F(Schedule, QuarterPastStrikesOnce) {
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 10, 7, 12), local_time(2026, 12, 16, 10, 15), 1, 0));
}

TEST_F(Schedule, HalfPastStrikesTwice) {
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 10, 15), local_time(2026, 12, 16, 10, 30), 2, 0));
}

TEST_F(Schedule, QuarterToStrikesThreeTimes) {
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 10, 30), local_time(2026, 12, 16, 10, 45), 3, 0));
}

TEST_F(Schedule, FullHourStrikesFourThenTheHour) {
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 13, 50), local_time(2026, 12, 16, 14, 0), 4, 2));
}

TEST_F(Schedule, NoonStrikesTwelve) {
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 11, 59, 59), local_time(2026, 12, 16, 12, 0), 4, 12));
}

TEST_F(Schedule, EveningWindowEnds) {
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 20, 50), local_time(2026, 12, 17, 8, 0), 4, 8));
}

TEST_F(Schedule, HourlySkipsTheQuarters) {
    config.interval_min = 60;
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 10, 0), local_time(2026, 12, 16, 11, 0), 4, 11));
}

TEST_F(Schedule, HalfHourlyRingsHalfPast) {
    config.interval_min = 30;
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 10, 0), local_time(2026, 12, 16, 10, 30), 2, 0));
}

TEST_F(Schedule, SundayOnly) {
    config.interval_min = 60;
    config.weekdays     = 1u << 0;
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 10, 0), local_time(2026, 12, 20, 8, 0), 4, 8));
}

TEST_F(Schedule, WindowAcrossMidnight) {
    config.interval_min = 30;
    config.start_hour   = 20;
    config.end_hour     = 6;
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 5, 40), local_time(2026, 12, 16, 20, 0), 4, 8));
}

TEST_F(Schedule, DaylightSavingStart) {
    // 29 Mar 2026: clocks jump from 02:00 to 03:00; the window is 8..21, the first ring is 08:00 summer time.
    EXPECT_TRUE(next_is(config, local_time(2026, 3, 29, 1, 0), local_time(2026, 3, 29, 8, 0), 4, 8));
}

TEST_F(Schedule, QuietPeriodSkipsSlots) {
    config.quiet_periods[0] = QuietPeriod{0x7F, 12, 30, 14, 30};
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 12, 20), local_time(2026, 12, 16, 14, 30), 2, 0));
}

TEST_F(Schedule, QuietPeriodOnOtherDays) {
    config.quiet_periods[0] = QuietPeriod{1u << 0, 12, 30, 14, 30}; // Sundays only; Wednesday rings
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 12, 20), local_time(2026, 12, 16, 12, 30), 2, 0));
}

TEST_F(Schedule, QuietPeriodAcrossMidnight) {
    config.start_hour       = 0;
    config.end_hour         = 0;
    config.quiet_periods[1] = QuietPeriod{0x7F, 22, 0, 6, 0};
    EXPECT_TRUE(next_is(config, local_time(2026, 12, 16, 21, 50), local_time(2026, 12, 17, 6, 0), 4, 6));
}

TEST_F(Schedule, AlarmBeforeTheWindow) {
    config.alarms[0] = Alarm{0x3E, 6, 45, 0}; // Monday..Friday
    EXPECT_TRUE(
        next_is(config, local_time(2026, 12, 16, 5, 0), local_time(2026, 12, 16, 6, 45), 0, 0, EventKind::Alarm));
}

TEST_F(Schedule, AlarmReplacesTheSlot) {
    config.alarms[0] = Alarm{0x7F, 8, 0, 0};
    EXPECT_TRUE(
        next_is(config, local_time(2026, 12, 16, 7, 50), local_time(2026, 12, 16, 8, 0), 0, 0, EventKind::Alarm));
}

TEST_F(Schedule, AlarmRingsInQuietTime) {
    config.alarms[0]        = Alarm{0x7F, 8, 0, 0};
    config.quiet_periods[0] = QuietPeriod{0x7F, 7, 0, 9, 0};
    EXPECT_TRUE(
        next_is(config, local_time(2026, 12, 16, 7, 50), local_time(2026, 12, 16, 8, 0), 0, 0, EventKind::Alarm));
}

TEST_F(Schedule, AlarmCarriesItsBursts) {
    config.alarms[0] = Alarm{0x7F, 8, 0, 5};
    auto const event = bell_tower::next_event(config, local_time(2026, 12, 16, 7, 50));
    ASSERT_TRUE(event.has_value());
    EXPECT_EQ(event->bursts, 5);
}

TEST_F(Schedule, SaturdayAlarm) {
    config.alarms[1] = Alarm{1u << 6, 7, 30, 0}; // Saturday
    config.weekdays  = 0;
    EXPECT_TRUE(
        next_is(config, local_time(2026, 12, 16, 10, 0), local_time(2026, 12, 19, 7, 30), 0, 0, EventKind::Alarm));
}

TEST_F(Schedule, NoDaysMeansNoEvent) {
    config.weekdays = 0;
    EXPECT_FALSE(bell_tower::next_event(config, local_time(2026, 12, 16, 10, 0)).has_value());
}

} // namespace
