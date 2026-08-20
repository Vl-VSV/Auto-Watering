#include "WateringPlanBuilder.h"

#include <algorithm>

namespace {

uint16_t durationForNode(const NodeSetup &node, const CalibrationConfig &calibration,
                          bool ignoreSchedule) {
    if (!ignoreSchedule && node.secondsUntilNextWatering > 0) {
        return 0;  // not due yet
    }
    if (node.plantProfileIndex >= calibration.profileCount) {
        return 0;  // no profile assigned / stale index
    }

    const PlantProfile &profile = calibration.profiles[node.plantProfileIndex];
    uint32_t totalMl = static_cast<uint32_t>(profile.mlPerWatering) * node.plantCount;
    uint32_t durationSec = totalMl * calibration.secondsPer100ml / 100;
    return static_cast<uint16_t>(std::min<uint32_t>(durationSec, UINT16_MAX));
}

}  // namespace

WateringData WateringPlanBuilder::build(const NodeConfig &nodes, const CalibrationConfig &calibration,
                                         bool ignoreSchedule) const {
    WateringData plan;
    plan.nodeCount = nodes.nodeCount;

    for (uint8_t i = 0; i < nodes.nodeCount; i++) {
        plan.nodeDurationSec[i] = durationForNode(nodes.nodes[i], calibration, ignoreSchedule);
    }

    return plan;
}

uint32_t WateringPlanBuilder::nextSleepDurationSec(const NodeConfig &nodes) const {
    if (nodes.nodeCount == 0) {
        return 0;
    }

    uint32_t minSeconds = UINT32_MAX;
    for (uint8_t i = 0; i < nodes.nodeCount; i++) {
        minSeconds = std::min(minSeconds, nodes.nodes[i].secondsUntilNextWatering);
    }
    return minSeconds;
}

void WateringPlanBuilder::advance(NodeConfig &nodes, const CalibrationConfig &calibration,
                                   const WateringData &plan, uint32_t sleptSec) const {
    for (uint8_t i = 0; i < nodes.nodeCount; i++) {
        NodeSetup &node = nodes.nodes[i];
        if (plan.nodeDurationSec[i] > 0) {
            uint16_t waterEveryHours = 24;
            if (node.plantProfileIndex < calibration.profileCount) {
                waterEveryHours = calibration.profiles[node.plantProfileIndex].waterEveryHours;
            }
            node.secondsUntilNextWatering = static_cast<uint32_t>(waterEveryHours) * 3600UL;
        } else if (node.secondsUntilNextWatering > sleptSec) {
            node.secondsUntilNextWatering -= sleptSec;
        } else {
            node.secondsUntilNextWatering = 0;
        }
    }
}
