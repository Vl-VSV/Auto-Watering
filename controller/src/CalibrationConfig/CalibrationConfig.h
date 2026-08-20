#pragma once

#include <cstdint>

#include "config/config.h"

// One entry in the plant database: how much water a single plant of this
// kind wants per watering, in millilitres, and how often it should be
// watered. Hours (not days) so short cycles — "every 6 hours" — are
// representable too, not just whole-day intervals.
struct PlantProfile {
    char name[24] = "";
    uint16_t mlPerWatering = 0;
    uint16_t waterEveryHours = 24;
};

// System-wide pump calibration plus the plant database. secondsPer100ml
// converts a target water volume into pump run time; profiles is what
// NodeConfig::NodeSetup::plantProfileIndex points into.
struct CalibrationConfig {
    uint16_t secondsPer100ml = 0;
    PlantProfile profiles[MAX_PLANT_PROFILES];
    uint8_t profileCount = 0;
};
