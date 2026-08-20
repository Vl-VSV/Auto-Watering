#include "WebPortal.h"

#include <LittleFS.h>
#include <WiFi.h>

#include "Log/Log.h"
#include "config/config.h"

WebPortal::WebPortal(SettingsStore &settingsStore) : _settingsStore(settingsStore), _server(80) {}

void WebPortal::begin() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);

    // Catch-all: every DNS query resolves to the AP's own IP, which is what
    // makes phones detect a captive portal and auto-open the sign-in page.
    _dnsServer.start(53, "*", WiFi.softAPIP());

    registerRoutes();
    _server.begin();
    LOG("WebPortal: AP '%s' at %s", AP_SSID, WiFi.softAPIP().toString().c_str());
}

void WebPortal::stop() {
    _dnsServer.stop();
    _server.end();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
}

void WebPortal::registerRoutes() {
    _server.on(AsyncURIMatcher::exact("/api/nodes"), HTTP_GET,
               [this](AsyncWebServerRequest *request) {
                   AsyncJsonResponse *response = new AsyncJsonResponse();
                   SettingsStore::nodeConfigToJson(_settingsStore.loadNodes(), response->getRoot());
                   response->setLength();
                   request->send(response);
               });

    _server.on(AsyncURIMatcher::exact("/api/nodes"), HTTP_POST,
               [this](AsyncWebServerRequest *request, JsonVariant &json) {
                   NodeConfig nodes = SettingsStore::nodeConfigFromJson(json);
                   // Any settings change restarts the watering countdown —
                   // secondsUntilNextWatering is schedule state, not
                   // something the client is meant to set directly.
                   for (uint8_t i = 0; i < nodes.nodeCount; i++) {
                       nodes.nodes[i].secondsUntilNextWatering = 0;
                   }
                   bool ok = _settingsStore.saveNodes(nodes);
                   LOG("POST /api/nodes: %u nodes, save %s", nodes.nodeCount,
                       ok ? "ok" : "FAILED");
                   request->send(ok ? 200 : 500);
               });

    _server.on(AsyncURIMatcher::exact("/api/calibration"), HTTP_GET,
               [this](AsyncWebServerRequest *request) {
                   AsyncJsonResponse *response = new AsyncJsonResponse();
                   SettingsStore::calibrationToJson(_settingsStore.loadCalibration(),
                                                     response->getRoot());
                   response->setLength();
                   request->send(response);
               });

    _server.on(AsyncURIMatcher::exact("/api/calibration"), HTTP_POST,
               [this](AsyncWebServerRequest *request, JsonVariant &json) {
                   CalibrationConfig calibration = SettingsStore::calibrationFromJson(json);
                   bool ok = _settingsStore.saveCalibration(calibration);
                   LOG("POST /api/calibration: %u s/100ml, %u profiles, save %s",
                       calibration.secondsPer100ml, calibration.profileCount,
                       ok ? "ok" : "FAILED");
                   request->send(ok ? 200 : 500);
               });

    _server.on(AsyncURIMatcher::exact("/api/test-watering"), HTTP_POST,
               [this](AsyncWebServerRequest *request) {
                   if (_testWateringRequested) {
                       LOG("POST /api/test-watering: rejected, one already pending");
                       request->send(409, "text/plain", "A test watering is already running");
                       return;
                   }
                   LOG("POST /api/test-watering: queued for loop()");
                   _testWateringRequested = true;
                   request->send(202, "text/plain", "Test watering started");
               });

    _server.serveStatic("/", LittleFS, "/www/").setDefaultFile("index.html");

    // Anything unmatched (in particular the OS's captive-portal probe URLs,
    // e.g. /generate_204, /hotspot-detect.html) redirects to the UI — that
    // redirect is what most phones interpret as "this network needs sign-in".
    _server.onNotFound([](AsyncWebServerRequest *request) {
        request->redirect("/");
    });
}

bool WebPortal::consumeTestWateringRequest() {
    if (!_testWateringRequested) {
        return false;
    }
    _testWateringRequested = false;
    return true;
}
