//
// Created by thomasstahl on 19.12.26.
//

#include "ota.h"

#include <ArduinoOTA.h>
#include <ESP8266HTTPUpdateServer.h>
#include <ESP8266mDNS.h>

#ifndef BELL_TOWER_OTA_PASSWORD
#define BELL_TOWER_OTA_PASSWORD ""
#endif

namespace bell_tower::ota {
namespace {

constexpr char     ota_password[] = BELL_TOWER_OTA_PASSWORD;
constexpr char     upload_path[]  = "/update";
constexpr char     upload_user[]  = "admin";
constexpr uint16_t ota_port       = 8266;

ESP8266HTTPUpdateServer update_server;
bool                    started = false;

bool has_password() {
    return ota_password[0] != '\0';
}

} // namespace

void begin(ESP8266WebServer& server, char const* hostname) {
    if(started) {
        return;
    }
    if(has_password()) {
        update_server.setup(&server, upload_path, upload_user, ota_password);
        ArduinoOTA.setPassword(ota_password);
    } else {
        update_server.setup(&server, upload_path);
    }
    ArduinoOTA.setHostname(hostname);
    ArduinoOTA.setPort(ota_port);
    ArduinoOTA.setRebootOnSuccess(true);
    // The web UI runs mDNS; it only needs to announce the OTA service.
    ArduinoOTA.begin(false);
    MDNS.enableArduino(ota_port, has_password());
    started = true;
}

void handle() {
    if(started) {
        ArduinoOTA.handle();
    }
}

} // namespace bell_tower::ota
