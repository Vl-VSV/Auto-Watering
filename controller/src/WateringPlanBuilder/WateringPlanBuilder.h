#pragma once

#include <cstdint>

#include "CalibrationConfig/CalibrationConfig.h"
#include "NodeConfig/NodeConfig.h"
#include "WateringData/WateringData.h"

// Turns user config (which nodes exist, how many plants, which profile,
// pump calibration) into a WateringData plan ready for DataFormatter. Pure
// math — no GPIO, no UART, no filesystem.
class WateringPlanBuilder {
public:
    // Nodes whose NodeSetup::secondsUntilNextWatering is still > 0 get a
    // duration of 0 in the returned plan (not due yet) — this function
    // doesn't decide whether to skip a cycle entirely, just how long each
    // node should run if the cycle happens.
    //
    // ignoreSchedule bypasses that check (every node gets its computed
    // duration regardless of secondsUntilNextWatering) — for the "test
    // watering" button, where the point is to see actual volumes right now,
    // not to wait for the schedule.
    WateringData build(const NodeConfig &nodes, const CalibrationConfig &calibration,
                        bool ignoreSchedule = false) const;

    // How long the controller should sleep before the next node becomes due
    // — the minimum secondsUntilNextWatering across all configured nodes.
    // Returns 0 if any node is due right now (nothing to wait for), or if
    // there are no nodes configured at all.
    uint32_t nextSleepDurationSec(const NodeConfig &nodes) const;

    // Updates each node's secondsUntilNextWatering after a cycle: nodes the
    // plan actually watered (duration > 0) get reset from their profile's
    // waterEveryHours; nodes that were skipped get sleptSec subtracted
    // (floored at 0). Call this with the same plan build() produced, right
    // before persisting the updated NodeConfig via SettingsStore.
    void advance(NodeConfig &nodes, const CalibrationConfig &calibration, const WateringData &plan,
                 uint32_t sleptSec) const;
};
