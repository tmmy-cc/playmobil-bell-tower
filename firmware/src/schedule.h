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

struct BellEvent {
    time_t    at;
    uint8_t   strikes;
    EventKind kind;
};

/// Timer strikes for a slot that starts at `local`; 0 means silent (outside the window or in a quiet period).
[[nodiscard]] uint8_t strikes_at(Config const& config, std::tm const& local);

/// True when `local` falls into one of the quiet periods.
[[nodiscard]] bool in_quiet_period(Config const& config, std::tm const& local);

/// First timer slot or alarm strictly after `after`, searched up to eight days ahead. An alarm on a timer slot
/// replaces the slot.
[[nodiscard]] std::optional<BellEvent> next_event(Config const& config, time_t after);

} // namespace bell_tower

#endif
