//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_BELL_DRIVE_H
#define BELL_TOWER_BELL_DRIVE_H

#include <cstdint>

#include "config.h"

namespace bell_tower {

/// Keeps the servo switched off; call first thing after boot.
void begin_drive();

/// Strikes the bell `strikes` times, alternating sides. With a rest pause the bell returns to rest after each strike
/// and holds there; without one it swings from side to side.
void ring(Config const& config, uint8_t strikes);

/// Strikes the quarters, then after a pause the hours.
void ring_chime(Config const& config, uint8_t quarters, uint8_t hours);

/// Rings `bursts` alarm bursts, each quick strikes and then a short quiet; 0 rings until the tower is switched off.
void ring_alarm(Config const& config, uint8_t bursts);

/// Moves the crank gradually from `from_us`, where it stands, to `pulse_us` and holds it there, for calibrating the end
/// positions.
void hold_position(uint16_t from_us, uint16_t pulse_us, uint32_t hold_ms);

} // namespace bell_tower

#endif
