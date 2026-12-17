//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_WEB_UI_H
#define BELL_TOWER_WEB_UI_H

#include <cstdint>

#include "config.h"

namespace bell_tower::web {

enum class Mode { Station, SetupPortal };

enum class Outcome { NoClient, ClientDone, RestartRequested };

/// Serves the settings page. Returns when no client arrived within `wait_for_client_ms` (0 waits forever), when the
/// last client request is `client_idle_ms` old, when the page asks to sleep, or when a restart is needed.
[[nodiscard]] Outcome serve(Config& config, Mode mode, uint32_t wait_for_client_ms, uint32_t client_idle_ms);

} // namespace bell_tower::web

#endif
