//
// Created by thomasstahl on 17.12.26.
//

#pragma once
#ifndef BELL_TOWER_TEST_WEB_SERVER_H
#define BELL_TOWER_TEST_WEB_SERVER_H

#include <map>
#include <string>

#include "Arduino.h"

enum HTTPMethod { HTTP_GET, HTTP_POST };

/// Everything the server sent, in order.
inline std::string recorded_page;
/// Set once the "/" handler has run; clear it together with recorded_page to record the next page.
inline bool page_served = false;

class WiFiClient;

/// Records the page that the "/" handler produces on the first handleClient() call while page_served is clear.
class ESP8266WebServer {
  public:
    using Handler             = void (*)();
    using ContentTypeFunction = String (*)(String const&);
    enum ClientFuture { CLIENT_REQUEST_CAN_CONTINUE, CLIENT_REQUEST_IS_HANDLED };

    template<typename Hook>
    void addHook(Hook) {}

    explicit ESP8266WebServer(int) {}

    void on(char const* uri, HTTPMethod, Handler handler) {
        _routes[uri] = handler;
    }
    void onNotFound(Handler) {}
    void begin() {}
    void stop() {}
    void handleClient() {
        if(!page_served && _routes.count("/") != 0) {
            page_served = true;
            _routes["/"]();
        }
    }
    String arg(char const*) {
        return {};
    }
    bool hasArg(char const*) {
        return false;
    }
    void sendHeader(char const*, String const&) {}
    void send(int, char const*, char const* body) {
        recorded_page += body;
    }
    bool chunkedResponseModeStart(int, char const*) {
        return true;
    }
    void sendContent(char const* data, size_t size) {
        recorded_page.append(data, size);
    }
    void sendContent_P(char const* data) {
        recorded_page += data;
    }
    void chunkedResponseFinalize() {}

  private:
    std::map<std::string, Handler> _routes;
};

#endif
