#include <Arduino.h>
#include <esp_sleep.h>

#include <algorithm>

#include "DataFormatter/DataFormatter.h"
#include "DataTransmiter/DataTransmiter.h"
#include "Log/Log.h"
#include "PowerManager/PowerManager.h"
#include "SettingsStore/SettingsStore.h"
#include "WateringData/WateringData.h"
#include "WateringPlanBuilder/WateringPlanBuilder.h"
#include "WebPortal/WebPortal.h"
#include "config/config.h"

static PowerManager powerManager;
static DataTransmiter dataTransmiter(Serial1);
static DataFormatter dataFormatter;
static SettingsStore settingsStore;
static WateringPlanBuilder planBuilder;
static WebPortal webPortal(settingsStore);

static bool portalOpen = false;

// Sends the plan to the pump/chain and blocks for however long the longest
// node needs to run. Shared by the real cycle and the test-watering button —
// neither updates schedule state here, that's the caller's job.
void runPlan(const WateringData& plan) {
    uint16_t pumpDurationSec = plan.nodeCount > 0 ? plan.nodeDurationSec[0] : 0;
    uint16_t maxDurationSec = 0;
    for (uint8_t i = 0; i < plan.nodeCount; i++) {
        maxDurationSec = std::max(maxDurationSec, plan.nodeDurationSec[i]);
    }

    LOG("--- runPlan: %u nodes, pump %u s, longest node %u s ---", plan.nodeCount, pumpDurationSec,
        maxDurationSec);
    for (uint8_t i = 0; i < plan.nodeCount; i++) {
        LOG("  node %u (%s): %u s%s", i, i == 0 ? "local pump" : "chain", plan.nodeDurationSec[i],
            plan.nodeDurationSec[i] == 0 ? "  [skipped — not due]" : "");
    }

    powerManager.setNodesPowerOn(true);
    delay(100);  // let the chain's MCUs boot before the packet arrives
    dataTransmiter.send(dataFormatter.format(plan));
    powerManager.setPumpOn(true);
    delay(static_cast<unsigned long>(pumpDurationSec) * 1000UL);
    powerManager.setPumpOn(false);
    if (maxDurationSec > pumpDurationSec) {
        // A chain node still has water to deliver — keep the chain powered
        // (pump off) until the longest one is done.
        LOG("waiting %u s more for chain nodes to finish", maxDurationSec - pumpDurationSec);
        delay(static_cast<unsigned long>(maxDurationSec - pumpDurationSec) * 1000UL);
    }
    powerManager.setNodesPowerOn(false);
    LOG("--- runPlan done ---");
}

// Runs one watering cycle against the current config, persists the updated
// schedule state, and puts the MCU to sleep until the next node is due.
void runWateringCycleAndSleep() {
    NodeConfig nodes = settingsStore.loadNodes();
    CalibrationConfig calibration = settingsStore.loadCalibration();

    LOG("=== watering cycle ===");
    LOG("calibration: %u s per 100 ml, %u plant profiles", calibration.secondsPer100ml,
        calibration.profileCount);
    if (calibration.secondsPer100ml == 0) {
        LOG("WARNING: secondsPer100ml is 0 — every node computes to 0 s, nothing will be watered");
    }
    for (uint8_t i = 0; i < nodes.nodeCount; i++) {
        const NodeSetup& node = nodes.nodes[i];
        const char* profileName = node.plantProfileIndex < calibration.profileCount
                                      ? calibration.profiles[node.plantProfileIndex].name
                                      : "<INVALID INDEX>";
        LOG("  node %u: %u plant(s) of '%s', due in %lu s", i, node.plantCount, profileName,
            static_cast<unsigned long>(node.secondsUntilNextWatering));
    }

    WateringData plan = planBuilder.build(nodes, calibration);
    runPlan(plan);

    uint32_t sleepSec = planBuilder.nextSleepDurationSec(nodes);
    planBuilder.advance(nodes, calibration, plan, sleepSec);
    bool saved = settingsStore.saveNodes(nodes);
    LOG("schedule saved: %s. Countdown after this cycle:", saved ? "ok" : "FAILED");
    for (uint8_t i = 0; i < nodes.nodeCount; i++) {
        LOG("  node %u: due in %lu s", i,
            static_cast<unsigned long>(nodes.nodes[i].secondsUntilNextWatering));
    }

    powerManager.enterDeepSleep(sleepSec);
}

// Waters every node right now regardless of schedule, so the user can see
// actual volumes while tuning calibration. Doesn't touch
// secondsUntilNextWatering or go to sleep — purely a manual bench test.
void runTestWatering() {
    NodeConfig nodes = settingsStore.loadNodes();
    CalibrationConfig calibration = settingsStore.loadCalibration();

    LOG("=== TEST watering (schedule ignored, countdown untouched) ===");
    WateringData plan = planBuilder.build(nodes, calibration, /*ignoreSchedule=*/true);
    runPlan(plan);
}

void setup() {
    logBegin();
    LOG("=== boot: Auto Watering Controller ===");

    powerManager.begin();
    dataTransmiter.begin();
    bool fsMounted = settingsStore.begin();
    LOG("LittleFS mounted: %s", fsMounted ? "yes" : "NO — settings fall back to defaults");

    bool firstBoot = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_UNDEFINED;
    LOG("wake cause: %s", firstBoot ? "power-on / reset → opening config portal"
                                    : "deep sleep timer → watering cycle");
    if (firstBoot) {
        webPortal.begin();
        portalOpen = true;
        LOG("portal up: SSID '%s', config window %lu s", AP_SSID,
            static_cast<unsigned long>(WIFI_WINDOW_MS / 1000UL));
    } else {
        runWateringCycleAndSleep();  // does not return
    }
}

void loop() {
    if (!portalOpen) {
        return;
    }

    if (powerManager.configWindowExpired()) {
        LOG("config window expired — closing portal");
        webPortal.stop();
        portalOpen = false;
        runWateringCycleAndSleep();  // does not return
        return;
    }

    if (webPortal.consumeTestWateringRequest()) {
        runTestWatering();
    }
}
