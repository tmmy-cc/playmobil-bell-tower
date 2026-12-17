//
// Created by thomasstahl on 17.12.26.
//

#include "bell_drive.h"

#include <algorithm>
#include <cmath>

#include <Arduino.h>
#include <Servo.h>

namespace bell_tower {
namespace {

constexpr uint8_t  servo_pin         = D5; // GPIO14, servo signal
constexpr uint8_t  power_pin         = D8; // GPIO15, gate of the 2N7002 in the servo's ground lead
constexpr uint16_t servo_min_us      = 400;
constexpr uint16_t servo_max_us      = 2600;
constexpr uint32_t power_up_ms       = 150;
constexpr uint32_t frame_ms          = 10;
constexpr uint32_t settle_ms         = 400;
constexpr uint32_t min_half_swing_ms = 400; // SG90 needs about 0.3 s for the 176 deg crank travel

// Cosine easing: the crank slows into each end, the way a pendulum turns around.
void glide(Servo& servo, float from_us, float to_us, uint32_t duration_ms) {
    uint32_t const start = millis();
    for(uint32_t elapsed = 0; elapsed < duration_ms; elapsed = millis() - start) {
        float const progress = static_cast<float>(elapsed) / static_cast<float>(duration_ms);
        float const eased    = 0.5f - 0.5f * std::cos(static_cast<float>(PI) * progress);
        servo.writeMicroseconds(static_cast<int>(from_us + (to_us - from_us) * eased));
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

} // namespace

void begin_drive() {
    // D8 has a 10 kOhm pull-down on the D1 mini, which also holds the FET off during boot and deep sleep.
    pinMode(power_pin, OUTPUT);
    digitalWrite(power_pin, LOW);
    pinMode(servo_pin, INPUT);
}

void ring(Config const& config, uint8_t strikes) {
    if(strikes == 0) {
        return;
    }
    Servo servo;
    power_on(servo, config.pulse_rest_us);
    delay(settle_ms);

    uint32_t const half_swing = std::max<uint32_t>(config.half_swing_ms, min_half_swing_ms);
    float          position   = config.pulse_rest_us;
    bool           toward_a   = true;
    for(uint8_t i = 0; i < strikes; ++i) {
        float const target = toward_a ? config.pulse_side_a_us : config.pulse_side_b_us;
        // The first move starts from rest, halfway between the sides.
        glide(servo, position, target, i == 0 ? half_swing / 2 : half_swing);
        position = target;
        toward_a = !toward_a;
    }
    glide(servo, position, config.pulse_rest_us, half_swing / 2);
    delay(settle_ms);
    power_off(servo);
}

void hold_position(uint16_t pulse_us, uint32_t hold_ms) {
    Servo servo;
    power_on(servo, pulse_us);
    delay(hold_ms);
    power_off(servo);
}

} // namespace bell_tower
