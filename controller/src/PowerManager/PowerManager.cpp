#include "PowerManager.h"

#include <Arduino.h>
#include <esp_sleep.h>

#include "Log/Log.h"
#include "config/config.h"

void PowerManager::begin() {
    pinMode(PUMP_PIN, OUTPUT);
    pinMode(NODES_POWER_PIN, OUTPUT);
    setPumpOn(false);
    setNodesPowerOn(false);
    LOG("PowerManager: pump pin=%d, nodes power pin=%d, both LOW", PUMP_PIN, NODES_POWER_PIN);
}

void PowerManager::setPumpOn(bool on) {
    digitalWrite(PUMP_PIN, on ? HIGH : LOW);
    LOG("PUMP  %s", on ? "ON" : "OFF");
}

void PowerManager::setNodesPowerOn(bool on) {
    digitalWrite(NODES_POWER_PIN, on ? HIGH : LOW);
    LOG("NODES power %s", on ? "ON" : "OFF");
}

bool PowerManager::configWindowExpired() const { return millis() >= WIFI_WINDOW_MS; }

void PowerManager::enterDeepSleep(uint32_t sleepSec) {
    LOG("DEEP SLEEP for %lu s (%lu h %lu m) — see you on the other side",
        static_cast<unsigned long>(sleepSec), static_cast<unsigned long>(sleepSec / 3600),
        static_cast<unsigned long>((sleepSec % 3600) / 60));
#ifdef WATERING_DEBUG_LOG
    Serial.flush();  // the log line must be out before the USB peripheral dies
#endif
    esp_sleep_enable_timer_wakeup(static_cast<uint64_t>(sleepSec) * 1000000ULL);
    esp_deep_sleep_start();
}
