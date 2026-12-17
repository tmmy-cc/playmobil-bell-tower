//
// Created by thomasstahl on 17.12.26.
//

// Host stand-in for the parts of the ESP8266 Arduino core the web UI uses.

#pragma once
#ifndef BELL_TOWER_TEST_ARDUINO_H
#define BELL_TOWER_TEST_ARDUINO_H

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>

#define PROGMEM
#define PI 3.14159265358979
#define D5 14
#define D8 15
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1

using PGM_P = char const*;

class String {
  public:
    String() = default;
    String(char const* text) : _text(text != nullptr ? text : "") {}
    String(std::string text) : _text(std::move(text)) {}

    [[nodiscard]] char const* c_str() const {
        return _text.c_str();
    }
    [[nodiscard]] size_t length() const {
        return _text.size();
    }
    [[nodiscard]] long toInt() const {
        return std::atol(_text.c_str());
    }
    bool operator==(char const* other) const {
        return _text == other;
    }
    String operator+(String const& other) const {
        return String(_text + other._text);
    }
    String operator+(char const* other) const {
        return String(_text + other);
    }
    friend String operator+(char const* left, String const& right) {
        return String(std::string(left) + right._text);
    }

  private:
    std::string _text;
};

uint32_t millis();
void     delay(uint32_t ms);
void     pinMode(int pin, int mode);
void     digitalWrite(int pin, int value);

#endif
