//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_TEST_EEPROM_H
#define BELL_TOWER_TEST_EEPROM_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

class EEPROMClass {
  public:
    void begin(size_t) {}
    template<typename T>
    void get(size_t offset, T& value) {
        std::memcpy(&value, _bytes.data() + offset, sizeof(T));
    }
    template<typename T>
    void put(size_t offset, T const& value) {
        std::memcpy(_bytes.data() + offset, &value, sizeof(T));
    }
    uint8_t read(size_t offset) {
        return _bytes[offset];
    }
    void write(size_t offset, uint8_t value) {
        _bytes[offset] = value;
    }
    bool commit() {
        return true;
    }

  private:
    std::array<uint8_t, 1024> _bytes{};
};

extern EEPROMClass EEPROM;

#endif
