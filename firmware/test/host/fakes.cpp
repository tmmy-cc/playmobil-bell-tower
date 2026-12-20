//
// Created by thomasstahl on 20.12.26.
//

// Host stand-ins for the ESP8266 globals, the clock and the servo drive, shared by the host tests and the page
// renderer.

#include <cstdint>

#include "bell_drive.h"
#include "config.h"

#include "Arduino.h"
#include "EEPROM.h"
#include "ESP8266WebServer.h"
#include "ESP8266WiFi.h"
#include "ESP8266mDNS.h"

WiFiClass     WiFi;
MDNSResponder MDNS;
EEPROMClass   EEPROM;

namespace {
uint32_t fake_ms = 0;
}

// Every call moves the clock on, so the web UI's wait loops end.
uint32_t millis() {
    return fake_ms += 10;
}
void delay(uint32_t ms) {
    fake_ms += ms;
}
void pinMode(int, int) {}
void digitalWrite(int, int) {}

namespace bell_tower::ota {
void begin(ESP8266WebServer&, char const*) {}
void handle() {}
} // namespace bell_tower::ota

namespace bell_tower {
void begin_drive() {}
void ring(Config const&, uint8_t) {}
void ring_alarm(Config const&, uint8_t) {}
void hold_position(uint16_t, uint16_t, uint32_t) {}
} // namespace bell_tower
