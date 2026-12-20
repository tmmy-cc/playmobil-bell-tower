//
// Created by thomasstahl on 20.12.26.
//

#pragma once
#ifndef BELL_TOWER_TEST_PAGE_H
#define BELL_TOWER_TEST_PAGE_H

#include <string>

#include "config.h"
#include "web_ui.h"

namespace bell_tower::test {

/// Settings with WiFi, two quiet periods and two alarms, as a tower in use has them.
[[nodiscard]] Config sample_config();

/// The page the web UI serves at "/" in `mode`, rendered with the host stand-ins.
[[nodiscard]] std::string render_page(Config config, web::Mode mode);

} // namespace bell_tower::test

#endif
