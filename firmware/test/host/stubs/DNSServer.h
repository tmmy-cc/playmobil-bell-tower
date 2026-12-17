//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_TEST_DNS_SERVER_H
#define BELL_TOWER_TEST_DNS_SERVER_H

#include <cstdint>

#include "ESP8266WiFi.h"

class DNSServer {
  public:
    void start(uint16_t, char const*, IPAddress) {}
    void processNextRequest() {}
    void stop() {}
};

#endif
