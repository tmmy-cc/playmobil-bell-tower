//
// Created by thomasstahl on 17.12.26.
//

#include "bell_drive.h"

#include <algorithm>
#include <cstdlib>

#include <Arduino.h>
#include <Servo.h>

namespace bell_tower {
namespace {

constexpr uint8_t  servo_pin                = D5; // GPIO14, servo signal
constexpr uint8_t  power_pin                = D8; // GPIO15, gate of the 2N7002 in the servo's ground lead
constexpr uint16_t servo_min_us             = 400;
constexpr uint16_t servo_max_us             = 2600;
constexpr uint32_t power_up_ms              = 150;
constexpr uint32_t frame_ms                 = 10;
constexpr uint32_t settle_ms                = 400;
constexpr uint32_t group_gap_ms             = 1500; // between the quarters and the hours of a chime
constexpr uint8_t  alarm_strikes            = 4;    // quick strikes per alarm burst
constexpr uint32_t alarm_gap_ms             = 1000; // quiet between alarm bursts
constexpr uint32_t alarm_rest_ms            = 100;  // short stop at rest after each quick alarm strike
constexpr uint32_t position_speed_us_per_ms = 2;    // calibration moves: 1000 us of travel in 0.5 s

// Speed profile of one crank move.
enum class Profile {
    Steady,   ///< constant speed
    SpeedUp,  ///< even acceleration from standstill to twice the average speed
    SlowDown, ///< even deceleration from twice the average speed to standstill
};

float shape(Profile profile, float progress) {
    switch(profile) {
    case Profile::SpeedUp:
        return progress * progress;
    case Profile::SlowDown:
        return 1.0f - (1.0f - progress) * (1.0f - progress);
    case Profile::Steady:
        break;
    }
    return progress;
}

void move(Servo& servo, float from_us, float to_us, uint32_t duration_ms, Profile profile) {
    uint32_t const start = millis();
    for(uint32_t elapsed = 0; elapsed < duration_ms; elapsed = millis() - start) {
        float const progress = static_cast<float>(elapsed) / static_cast<float>(duration_ms);
        servo.writeMicroseconds(static_cast<int>(from_us + (to_us - from_us) * shape(profile, progress)));
        delay(frame_ms);
    }
    servo.writeMicroseconds(static_cast<int>(to_us));
}

void power_on(Servo& servo, uint16_t pulse_us) {
    digitalWrite(power_pin, HIGH);
    delay(power_up_ms);
    servo.attach(servo_pin, servo_min_us, servo_max_us);
    servo.writeMicroseconds(pulse_us);
}

// The signal pin goes high-impedance before the ground is cut; a driven pin would feed the switched-off servo
// through its input.
void power_off(Servo& servo) {
    servo.detach();
    pinMode(servo_pin, INPUT);
    digitalWrite(power_pin, LOW);
}

// The clapper strikes when the bell turns at a side. The linkage turns it sharply when the crank runs into its dead
// point at full speed, so every move keeps full speed at the sides. At rest the crank starts and stops evenly: a jerk
// there throws the clapper against the rim between the strikes.
// A side-to-side swing takes swing_ms, and a move between rest and a side half of it. Speeding up from rest meets the
// side at twice the average speed; at short swing times that is more than the servo can do, and it runs at its top
// speed. Starts and ends at rest; without a rest pause the bell swings through from side to side.
void strike(Servo& servo, Config const& config, uint8_t strikes, uint32_t swing_ms, uint32_t rest_pause_ms) {
    if(strikes == 0) {
        return;
    }
    float const rest    = config.pulse_rest_us;
    auto const  side_of = [&config](uint8_t index) {
        return static_cast<float>(index % 2 == 0 ? config.pulse_side_a_us : config.pulse_side_b_us);
    };
    uint32_t const leg_ms = swing_ms / 2;
    if(rest_pause_ms == 0) {
        move(servo, rest, side_of(0), leg_ms, Profile::SpeedUp);
        for(uint8_t i = 1; i < strikes; ++i) {
            move(servo, side_of(i - 1), side_of(i), swing_ms, Profile::Steady);
        }
        move(servo, side_of(strikes - 1), rest, leg_ms, Profile::SlowDown);
        return;
    }
    for(uint8_t i = 0; i < strikes; ++i) {
        move(servo, rest, side_of(i), leg_ms, Profile::SpeedUp);
        move(servo, side_of(i), rest, leg_ms, Profile::SlowDown);
        if(i + 1 < strikes) {
            delay(rest_pause_ms);
        }
    }
}

uint32_t swing_ms_of(Config const& config) {
    return std::max<uint32_t>(config.half_swing_ms, min_half_swing_ms);
}

void alarm_burst(Servo& servo, Config const& config) {
    strike(servo, config, alarm_strikes, min_half_swing_ms, alarm_rest_ms);
    delay(alarm_gap_ms);
}

} // namespace

void begin_drive() {
    // D8 has a 10 kOhm pull-down on the D1 mini, which also holds the FET off during boot and deep sleep.
    pinMode(power_pin, OUTPUT);
    digitalWrite(power_pin, LOW);
    pinMode(servo_pin, INPUT);
}

void ring(Config const& config, uint8_t strikes) {
    ring_chime(config, strikes, 0);
}

void ring_chime(Config const& config, uint8_t quarters, uint8_t hours) {
    if(quarters == 0 && hours == 0) {
        return;
    }
    Servo servo;
    power_on(servo, config.pulse_rest_us);
    delay(settle_ms);
    strike(servo, config, quarters, swing_ms_of(config), config.rest_pause_ms);
    if(quarters != 0 && hours != 0) {
        delay(group_gap_ms);
    }
    strike(servo, config, hours, swing_ms_of(config), config.rest_pause_ms);
    delay(settle_ms);
    power_off(servo);
}

void ring_alarm(Config const& config, uint8_t bursts) {
    Servo servo;
    power_on(servo, config.pulse_rest_us);
    delay(settle_ms);
    for(uint8_t i = 0; bursts == 0 || i < bursts; ++i) {
        alarm_burst(servo, config);
    }
    power_off(servo);
}

void hold_position(uint16_t from_us, uint16_t pulse_us, uint32_t hold_ms) {
    // Starting from where the crank stands and moving there gradually keeps the servo from stalling on a long jump.
    Servo servo;
    power_on(servo, from_us);
    delay(settle_ms);
    auto const distance_us = static_cast<uint32_t>(std::abs(static_cast<int>(pulse_us) - static_cast<int>(from_us)));
    move(servo, from_us, pulse_us, std::max<uint32_t>(distance_us / position_speed_us_per_ms, frame_ms),
         Profile::Steady);
    delay(hold_ms);
    power_off(servo);
}

} // namespace bell_tower
