#pragma once

#include <DNSServer.h>
#include <ESPAsyncWebServer.h>

#include "SettingsStore/SettingsStore.h"

// Owns the Wi-Fi access point and the HTTP server for the config portal.
// Serves the UI (static files from LittleFS) and the REST API
// (GET/POST /api/nodes, /api/calibration) backed by SettingsStore.
//
// Also runs a catch-all DNS server so phones auto-open the portal on
// connect (captive portal behavior): every domain resolves to the AP's own
// IP, and any unmatched HTTP path redirects to "/" — between the two, iOS
// and Android's connectivity checks trigger the "sign in to network" prompt.
//
// begin()/stop() are called from outside based on the config window timer
// (see PowerManager) — this class doesn't know about that timer itself.
//
// POST /api/test-watering doesn't run the watering cycle inline: the async
// HTTP callback runs off the main loop, and blocking it for the seconds (or
// minutes, across several nodes) a real watering cycle takes risks starving
// the network stack or tripping the watchdog. Instead it just raises a
// request flag; main.cpp's loop() polls consumeTestWateringRequest() and
// runs the actual cycle there, same as it does for a scheduled one.
class WebPortal {
public:
    explicit WebPortal(SettingsStore &settingsStore);

    void begin();
    void stop();

    // True at most once per POST /api/test-watering — clears the flag on
    // read, so the caller (main.cpp) is the single consumer.
    bool consumeTestWateringRequest();

private:
    void registerRoutes();

    SettingsStore &_settingsStore;
    AsyncWebServer _server;
    DNSServer _dnsServer;
    volatile bool _testWateringRequested = false;
};
