//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_TEST_MDNS_H
#define BELL_TOWER_TEST_MDNS_H

#include <cstdint>

class MDNSResponder {
  public:
    bool begin(char const*) {
        return true;
    }
    void addService(char const*, char const*, uint16_t) {}
    void update() {}
    void close() {}
};

extern MDNSResponder MDNS;

#endif
