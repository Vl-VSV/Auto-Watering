#include "SettingsStore.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

namespace {

const char *const NODES_PATH = "/config/nodes.json";
const char *const CALIBRATION_PATH = "/config/calibration.json";

// Sized generously above the largest expected document (MAX_NODES /
// MAX_PLANT_PROFILES entries) — ArduinoJson's JsonDocument grows as needed,
// this just avoids repeated reallocation.
const size_t JSON_CAPACITY = 4096;

void nodeSetupToJson(const NodeSetup &setup, JsonObject dst) {
    dst["plantCount"] = setup.plantCount;
    dst["plantProfileIndex"] = setup.plantProfileIndex;
    dst["secondsUntilNextWatering"] = setup.secondsUntilNextWatering;
}

NodeSetup nodeSetupFromJson(JsonObjectConst src) {
    NodeSetup setup;
    setup.plantCount = src["plantCount"] | setup.plantCount;
    setup.plantProfileIndex = src["plantProfileIndex"] | setup.plantProfileIndex;
    setup.secondsUntilNextWatering =
        src["secondsUntilNextWatering"] | setup.secondsUntilNextWatering;
    return setup;
}

void plantProfileToJson(const PlantProfile &profile, JsonObject dst) {
    dst["name"] = profile.name;
    dst["mlPerWatering"] = profile.mlPerWatering;
    dst["waterEveryHours"] = profile.waterEveryHours;
}

PlantProfile plantProfileFromJson(JsonObjectConst src) {
    PlantProfile profile;
    strlcpy(profile.name, src["name"] | "", sizeof(profile.name));
    profile.mlPerWatering = src["mlPerWatering"] | profile.mlPerWatering;
    profile.waterEveryHours = src["waterEveryHours"] | profile.waterEveryHours;
    return profile;
}

// Seeded on first boot (no calibration.json saved yet) so the plant
// database isn't empty and the web UI has realistic starting points to
// edit instead of a blank list. secondsPer100ml of 12 is a reasonable
// starting guess for a small watering pump — the user is expected to
// re-measure and correct it for their actual hardware.
CalibrationConfig defaultCalibration() {
    CalibrationConfig config;
    config.secondsPer100ml = 12;

    auto addProfile = [&](const char *name, uint16_t mlPerWatering, uint16_t waterEveryHours) {
        PlantProfile &profile = config.profiles[config.profileCount++];
        strlcpy(profile.name, name, sizeof(profile.name));
        profile.mlPerWatering = mlPerWatering;
        profile.waterEveryHours = waterEveryHours;
    };
    addProfile("Фикус", 200, 72);     // раз в 3 дня
    addProfile("Орхидея", 100, 168);  // раз в 7 дней
    addProfile("Фиалка", 50, 48);     // раз в 2 дня

    return config;
}

// Reads `path` into `doc`. Returns false if the file is missing or isn't
// valid JSON — callers fall back to a default-constructed struct.
bool readJsonFile(const char *path, JsonDocument &doc) {
    if (!LittleFS.exists(path)) {
        return false;
    }
    File file = LittleFS.open(path, "r");
    if (!file) {
        return false;
    }
    DeserializationError error = deserializeJson(doc, file);
    file.close();
    return error == DeserializationError::Ok;
}

bool writeJsonFile(const char *path, const JsonDocument &doc) {
    File file = LittleFS.open(path, "w");
    if (!file) {
        return false;
    }
    bool ok = serializeJson(doc, file) > 0;
    file.close();
    return ok;
}

}  // namespace

bool SettingsStore::begin() {
    if (!LittleFS.begin(true)) {
        return false;
    }
    LittleFS.mkdir("/config");  // no-op if it already exists
    return true;
}

NodeConfig SettingsStore::loadNodes() const {
    JsonDocument doc;
    if (!readJsonFile(NODES_PATH, doc)) {
        return NodeConfig();
    }
    return nodeConfigFromJson(doc);
}

bool SettingsStore::saveNodes(const NodeConfig &config) const {
    JsonDocument doc;
    nodeConfigToJson(config, doc);
    return writeJsonFile(NODES_PATH, doc);
}

CalibrationConfig SettingsStore::loadCalibration() const {
    JsonDocument doc;
    if (!readJsonFile(CALIBRATION_PATH, doc)) {
        return defaultCalibration();
    }
    return calibrationFromJson(doc);
}

bool SettingsStore::saveCalibration(const CalibrationConfig &config) const {
    JsonDocument doc;
    calibrationToJson(config, doc);
    return writeJsonFile(CALIBRATION_PATH, doc);
}

NodeConfig SettingsStore::nodeConfigFromJson(JsonVariantConst doc) {
    NodeConfig config;
    JsonArrayConst nodes = doc["nodes"].as<JsonArrayConst>();
    for (JsonObjectConst node : nodes) {
        if (config.nodeCount >= MAX_NODES) {
            break;
        }
        config.nodes[config.nodeCount++] = nodeSetupFromJson(node);
    }
    return config;
}

void SettingsStore::nodeConfigToJson(const NodeConfig &config, JsonVariant doc) {
    JsonArray nodes = doc["nodes"].to<JsonArray>();
    for (uint8_t i = 0; i < config.nodeCount; i++) {
        nodeSetupToJson(config.nodes[i], nodes.add<JsonObject>());
    }
}

CalibrationConfig SettingsStore::calibrationFromJson(JsonVariantConst doc) {
    CalibrationConfig config;
    config.secondsPer100ml = doc["secondsPer100ml"] | config.secondsPer100ml;

    JsonArrayConst profiles = doc["profiles"].as<JsonArrayConst>();
    for (JsonObjectConst profile : profiles) {
        if (config.profileCount >= MAX_PLANT_PROFILES) {
            break;
        }
        config.profiles[config.profileCount++] = plantProfileFromJson(profile);
    }
    return config;
}

void SettingsStore::calibrationToJson(const CalibrationConfig &config, JsonVariant doc) {
    doc["secondsPer100ml"] = config.secondsPer100ml;

    JsonArray profiles = doc["profiles"].to<JsonArray>();
    for (uint8_t i = 0; i < config.profileCount; i++) {
        plantProfileToJson(config.profiles[i], profiles.add<JsonObject>());
    }
}
