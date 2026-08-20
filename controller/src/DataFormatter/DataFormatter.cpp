#include "DataFormatter.h"

PackedPacket DataFormatter::format(const WateringData &data) const {
    // data.nodeDurationSec[0] is the controller's own pump — local only,
    // never transmitted. Only downstream chain nodes (index 1..) go out.
    uint8_t chainNodeCount = data.nodeCount > 0 ? data.nodeCount - 1 : 0;

    PackedPacket packet;
    packet.bytes[0] = chainNodeCount;
    packet.length = 1;

    for (uint8_t i = 0; i < chainNodeCount; i++) {
        uint16_t duration = data.nodeDurationSec[i + 1];
        packet.bytes[packet.length++] = static_cast<uint8_t>(duration >> 8);    // high byte
        packet.bytes[packet.length++] = static_cast<uint8_t>(duration & 0xFF);  // low byte
    }

    return packet;
}
