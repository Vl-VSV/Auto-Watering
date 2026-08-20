#include "DataTransmiter.h"

#include "Log/Log.h"
#include "config/config.h"

DataTransmiter::DataTransmiter(HardwareSerial& serial) : _serial(serial) {}

void DataTransmiter::begin() {
    _serial.begin(NODES_UART_BAUD, SERIAL_8N1, NODES_RX_PIN, NODES_TX_PIN);
    LOG("UART: %d baud, TX=%d RX=%d", NODES_UART_BAUD, NODES_TX_PIN, NODES_RX_PIN);
}

void DataTransmiter::send(const PackedPacket& packet) {
#ifdef WATERING_DEBUG_LOG
    // Raw hex first: this is the ground truth to compare against whatever
    // the first chain node reports receiving.
    Serial.printf("[%8lu] TX %u bytes:", millis(), packet.length);
    for (uint8_t i = 0; i < packet.length; i++) {
        Serial.printf(" %02X", packet.bytes[i]);
    }
    Serial.println();

    // Then the same bytes decoded per the wire format, so a mismatch
    // between intent and encoding (byte order, off-by-one node count) is
    // visible without decoding hex by hand.
    if (packet.length > 0) {
        uint8_t chainNodeCount = packet.bytes[0];
        LOG("TX decoded: chainNodeCount=%u", chainNodeCount);
        for (uint8_t i = 0; i < chainNodeCount; i++) {
            uint8_t offset = 1 + i * 2;
            if (offset + 1 >= packet.length) {
                LOG("  chain node %u: TRUNCATED (packet too short)", i + 1);
                break;
            }
            uint16_t duration = (static_cast<uint16_t>(packet.bytes[offset]) << 8) |
                                packet.bytes[offset + 1];
            LOG("  chain node %u -> %u s", i + 1, duration);
        }
    }
#endif

    _serial.write(packet.bytes, packet.length);
    _serial.flush();  // return only once the packet is actually on the wire
}
