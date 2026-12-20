//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_SCHEDULE_H
#define BELL_TOWER_SCHEDULE_H

#include <cstdint>
#include <ctime>
#include <optional>

#include "config.h"

namespace bell_tower {

enum class EventKind : uint8_t { Timer, Alarm };

/// What a timer slot rings: the quarters of the hour (1 at :15, 2 at :30, 3 at :45, 4 at :00), then at the full
/// hour, after a pause, the hour of the day (1..12).
struct Chime {
    uint8_t quarters;
    uint8_t hours;
};

struct BellEvent {
    time_t    at;
    Chime     chime;  ///< empty for an alarm
    uint8_t   bursts; ///< alarm bursts; 0 rings until switched off
    EventKind kind;
};

/// Chime for a timer slot that starts at `local`; no quarters means silent (outside the window, in a quiet period
/// or off the quarter hours).
[[nodiscard]] Chime chime_at(Config const& config, std::tm const& local);

/// True when `local` falls into one of the quiet periods.
[[nodiscard]] bool in_quiet_period(Config const& config, std::tm const& local);

/// First timer slot or alarm strictly after `after`, searched up to eight days ahead. An alarm on a timer slot
/// replaces the slot.
[[nodiscard]] std::optional<BellEvent> next_event(Config const& config, time_t after);

} // namespace bell_tower

#endif
