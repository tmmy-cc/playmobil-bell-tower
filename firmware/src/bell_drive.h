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

/// Swings the bell from rest to a side and back `strikes` times, alternating sides, holding at rest after each strike.
void ring(Config const& config, uint8_t strikes);

/// Holds the crank at one servo pulse width, for calibrating the end positions.
void hold_position(uint16_t pulse_us, uint32_t hold_ms);

} // namespace bell_tower

#endif
