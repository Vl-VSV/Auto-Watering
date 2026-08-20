#pragma once

#include <cstdint>

#include "config/config.h"

// Watering plan: how long each watering point should run. Index 0 is
// always the main pump on the controller board itself — it's local
// (PowerManager::setPumpOn()) and never goes out over the wire. Indices 1..
// are downstream chain nodes and are what DataFormatter packs into the
// chain packet.
struct WateringData {
    uint16_t nodeDurationSec[MAX_NODES] = {0};
    uint8_t nodeCount = 0;
};
