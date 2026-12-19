//
// Created by thomasstahl on 19.12.26.
//

#pragma once
#ifndef BELL_TOWER_OTA_H
#define BELL_TOWER_OTA_H

#include <ESP8266WebServer.h>

namespace bell_tower::ota {

/// Starts ArduinoOTA (espota, port 8266) and the browser upload page at /update on `server`. mDNS must already run.
void begin(ESP8266WebServer& server, char const* hostname);

/// Serves pending ArduinoOTA requests; a successful update restarts the board.
void handle();

} // namespace bell_tower::ota

#endif
