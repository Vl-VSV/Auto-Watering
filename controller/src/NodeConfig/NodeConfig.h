#pragma once

#include <cstdint>

#include "config/config.h"

// Per-node watering setup, as configured through the web portal. Combined
// with CalibrationConfig by WateringPlanBuilder to produce a WateringData
// plan — this struct alone doesn't know how long a node should actually run.
//
// secondsUntilNextWatering is state, not user-entered config, but it lives
// here (not in RAM) because the controller deep-sleeps between cycles: there
// is no RTC, so instead of an absolute "last watered" timestamp we keep a
// countdown that gets decremented by each sleep's duration and reset to
// PlantProfile::waterEveryHours worth of seconds once the node is watered.
struct NodeSetup {
    uint8_t plantCount = 1;
    uint8_t plantProfileIndex = 0;  // index into CalibrationConfig::profiles
    uint32_t secondsUntilNextWatering = 0;
};

// All configured nodes. Mirrors WateringData's node-count/array shape.
struct NodeConfig {
    NodeSetup nodes[MAX_NODES];
    uint8_t nodeCount = 0;
};
