#pragma once

#include <ArduinoJson.h>

#include "CalibrationConfig/CalibrationConfig.h"
#include "NodeConfig/NodeConfig.h"

// Owns LittleFS as the persistence layer for user-configured settings (plus
// the watering-schedule state that rides along with NodeConfig — see
// NodeSetup::secondsUntilNextWatering). Pure I/O: JSON in, struct out and
// back. No HTTP, no watering-plan math.
//
// If a config file is missing or fails to parse (first boot, or a reset
// mid-write), load*() returns a default rather than failing — callers don't
// need to special-case it. loadNodes() defaults to 0 nodes (nothing to
// water until the user adds some); loadCalibration() seeds a small plant
// database with realistic values instead of an empty one, so the web UI
// isn't a blank slate on first boot.
class SettingsStore {
public:
    // Mounts LittleFS. Returns false if the filesystem can't be mounted.
    bool begin();

    NodeConfig loadNodes() const;
    bool saveNodes(const NodeConfig &config) const;

    CalibrationConfig loadCalibration() const;
    bool saveCalibration(const CalibrationConfig &config) const;

    // JSON <-> struct conversions, exposed so WebPortal can parse a request
    // body / build a response with the exact same format load/save use —
    // one source of truth for the wire and on-disk JSON shape.
    // secondsUntilNextWatering is schedule state, not user config: callers
    // decode a POST body via nodeConfigFromJson() and it always comes back
    // zeroed, on the assumption that any settings change should restart the
    // watering countdown.
    static NodeConfig nodeConfigFromJson(JsonVariantConst doc);
    static void nodeConfigToJson(const NodeConfig &config, JsonVariant doc);

    static CalibrationConfig calibrationFromJson(JsonVariantConst doc);
    static void calibrationToJson(const CalibrationConfig &config, JsonVariant doc);
};
