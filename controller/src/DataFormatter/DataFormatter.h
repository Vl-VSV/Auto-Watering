#pragma once

#include <cstdint>

#include "WateringData/WateringData.h"
#include "config/config.h"

// A packed byte buffer ready to hand to DataTransmiter. Only the first
// `length` bytes of `bytes` are valid — the packet is trimmed to the
// nodes actually in use, no padding for absent nodes.
//
// Wire format: [nodeCount (1 byte)] + nodeCount * [duration, big-endian (2 bytes)].
// Each node reads the count, consumes its own leading 2 bytes, then forwards
// the rest with the count decremented by one — no end-of-packet marker needed.
struct PackedPacket {
    uint8_t bytes[1 + MAX_NODES * sizeof(uint16_t)];
    uint8_t length = 0;
};

// Packs a WateringData plan into the byte packet sent down the node chain.
// WateringData::nodeDurationSec[0] is the controller's own pump and stays
// local — it's never transmitted, only indices 1.. (the chain nodes) go out.
class DataFormatter {
public:
    PackedPacket format(const WateringData &data) const;
};
