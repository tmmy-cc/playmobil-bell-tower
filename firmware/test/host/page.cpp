//
// Created by thomasstahl on 20.12.26.
//

#include "page.h"

#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <tuple>

#include "ESP8266WebServer.h"

namespace bell_tower::test {

Config sample_config() {
    auto config = default_config();
    std::snprintf(config.wifi_ssid, sizeof(config.wifi_ssid), "%s", "Zuhause");
    config.quiet_periods[0] = QuietPeriod{0x7F, 12, 30, 14, 30};
    config.quiet_periods[1] = QuietPeriod{0x41, 19, 0, 20, 0};
    config.alarms[0]        = Alarm{0x3E, 6, 45, 0};
    config.alarms[1]        = Alarm{0x41, 8, 0, 12};
    return config;
}

std::string render_page(Config config, web::Mode mode) {
    setenv("TZ", local_time_zone, 1);
    tzset();
    recorded_page.clear();
    page_served = false;
    // No client keeps the page open, so serve() returns after its short waits on the fake clock.
    std::ignore = web::serve(config, mode, 1000, 1000);
    return recorded_page;
}

} // namespace bell_tower::test
