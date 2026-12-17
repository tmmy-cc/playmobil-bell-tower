//
// Created by thomasstahl on 17.12.26.
//

#include "schedule.h"

namespace bell_tower {
namespace {

constexpr int search_days = 8;

bool on_weekday(uint8_t weekdays, std::tm const& local) {
    return (weekdays & (1u << local.tm_wday)) != 0;
}

bool in_window(Config const& config, std::tm const& local) {
    if(!on_weekday(config.weekdays, local)) {
        return false;
    }
    int const hour = local.tm_hour;
    if(config.start_hour == config.end_hour) {
        return true;
    }
    if(config.start_hour < config.end_hour) {
        return hour >= config.start_hour && hour < config.end_hour;
    }
    // Window across midnight, e.g. 20..6.
    return hour >= config.start_hour || hour < config.end_hour;
}

std::optional<BellEvent> next_timer_slot(Config const& config, time_t after) {
    time_t const step = static_cast<time_t>(config.interval_min) * 60;
    std::tm      local{};
    localtime_r(&after, &local);
    // Slots sit on whole multiples of the interval in local time; time zone offsets are whole quarter hours.
    time_t candidate = after - local.tm_sec - static_cast<time_t>(local.tm_min % config.interval_min) * 60;
    while(candidate <= after) {
        candidate += step;
    }
    int const slots = search_days * 24 * 60 / config.interval_min;
    for(int i = 0; i < slots; ++i, candidate += step) {
        localtime_r(&candidate, &local);
        uint8_t const strikes = strikes_at(config, local);
        if(strikes != 0) {
            return BellEvent{candidate, strikes, EventKind::Timer};
        }
    }
    return std::nullopt;
}

std::optional<BellEvent> next_alarm(Alarm const& alarm, time_t after) {
    if(alarm.weekdays == 0) {
        return std::nullopt;
    }
    std::tm today{};
    localtime_r(&after, &today);
    for(int day = 0; day < search_days; ++day) {
        std::tm local = today;
        local.tm_mday += day;
        local.tm_hour  = alarm.hour;
        local.tm_min   = alarm.minute;
        local.tm_sec   = 0;
        local.tm_isdst = -1;
        // mktime normalises the date and the weekday.
        time_t const candidate = mktime(&local);
        if(candidate > after && on_weekday(alarm.weekdays, local)) {
            return BellEvent{candidate, alarm.strikes, EventKind::Alarm};
        }
    }
    return std::nullopt;
}

bool earlier(std::optional<BellEvent> const& candidate, std::optional<BellEvent> const& best) {
    if(!candidate) {
        return false;
    }
    if(!best) {
        return true;
    }
    // An alarm on the same minute as a timer slot takes its place.
    return candidate->at < best->at || (candidate->at == best->at && candidate->kind == EventKind::Alarm);
}

} // namespace

bool in_quiet_period(Config const& config, std::tm const& local) {
    int const minute_of_day = local.tm_hour * 60 + local.tm_min;
    for(auto const& period : config.quiet_periods) {
        if(!on_weekday(period.weekdays, local)) {
            continue;
        }
        int const  start  = period.start_hour * 60 + period.start_minute;
        int const  end    = period.end_hour * 60 + period.end_minute;
        bool const inside = start <= end ? minute_of_day >= start && minute_of_day < end
                                         : minute_of_day >= start || minute_of_day < end;
        if(inside) {
            return true;
        }
    }
    return false;
}

uint8_t strikes_at(Config const& config, std::tm const& local) {
    if(!in_window(config, local) || in_quiet_period(config, local)) {
        return 0;
    }
    switch(local.tm_min) {
    case 0:
        if(config.hour_strikes == HourStrikes::HourOfDay) {
            int const hour = local.tm_hour % 12;
            return hour == 0 ? 12 : static_cast<uint8_t>(hour);
        }
        return config.hour_count;
    case 30:
        return config.half_count;
    case 15:
    case 45:
        return config.quarter_count;
    default:
        return 0;
    }
}

std::optional<BellEvent> next_event(Config const& config, time_t after) {
    std::optional<BellEvent> best = next_timer_slot(config, after);
    for(auto const& alarm : config.alarms) {
        auto const candidate = next_alarm(alarm, after);
        if(earlier(candidate, best)) {
            best = candidate;
        }
    }
    return best;
}

} // namespace bell_tower
