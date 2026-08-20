#pragma once

#include <cstdint>

// Owns the two switched outputs on the main board: the pump relay/MOSFET
// and the power feed to the whole node chain. Also owns the deep sleep
// decision.
class PowerManager {
public:
    void begin();

    void setPumpOn(bool on);
    void setNodesPowerOn(bool on);

    // True once WIFI_WINDOW_MS has elapsed since begin() — the caller
    // should then stop the web portal and call enterDeepSleep().
    bool configWindowExpired() const;

    // Puts the whole MCU to sleep for sleepSec seconds — the caller (see
    // WateringPlanBuilder::nextSleepDurationSec) decides how long that
    // should be; this function just executes it.
    void enterDeepSleep(uint32_t sleepSec);
};
