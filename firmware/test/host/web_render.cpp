//
// Created by thomasstahl on 17.12.26.
//

// Renders the settings page on the host, with stand-ins for the ESP8266 libraries:
// c++ -std=c++17 -I test/host/stubs -I src test/host/web_render.cpp src/web_ui.cpp src/config.cpp src/schedule.cpp

#include <cstdio>
#include <cstdlib>
#include <tuple>

#include "bell_drive.h"
#include "config.h"
#include "web_ui.h"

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

int main(int argc, char** argv) {
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
    tzset();
    auto config = bell_tower::default_config();
    std::snprintf(config.wifi_ssid, sizeof(config.wifi_ssid), "%s", "Zuhause");
    config.quiet_periods[0] = bell_tower::QuietPeriod{0x7F, 12, 30, 14, 30};
    config.quiet_periods[1] = bell_tower::QuietPeriod{0x41, 19, 0, 20, 0};
    config.alarms[0]        = bell_tower::Alarm{0x3E, 6, 45, 20};
    config.alarms[1]        = bell_tower::Alarm{0x41, 8, 0, 12};

    bool const portal = argc > 2 && std::string(argv[2]) == "portal";
    std::ignore       = bell_tower::web::serve(
        config, portal ? bell_tower::web::Mode::SetupPortal : bell_tower::web::Mode::Station, 1000, 1000);
    std::string const& page = recorded_page;
    FILE*              out  = std::fopen(argc > 1 ? argv[1] : "page.html", "w");
    std::fwrite(page.data(), 1, page.size(), out);
    std::fclose(out);
    std::printf("%zu bytes\n", page.size());
    return page.empty() ? 1 : 0;
}
