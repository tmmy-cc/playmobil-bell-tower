//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_TEST_WIFI_H
#define BELL_TOWER_TEST_WIFI_H

#include "Arduino.h"

#define WIFI_AP 2

class IPAddress {
  public:
    [[nodiscard]] String toString() const {
        return "192.168.1.42";
    }
};

class WiFiClass {
  public:
    IPAddress softAPIP() {
        return {};
    }
    IPAddress localIP() {
        return {};
    }
    void mode(int) {}
    void softAP(char const*) {}
};

extern WiFiClass WiFi;

#endif
