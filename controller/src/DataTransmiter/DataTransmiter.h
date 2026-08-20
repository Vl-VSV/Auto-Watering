#pragma once

#include <HardwareSerial.h>

#include "DataFormatter/DataFormatter.h"

// Sends an already-packed node chain packet over a one-way UART link.
// Each downstream node reads its own leading bytes off the packet and
// forwards the remainder to the next node.
class DataTransmiter {
public:
    explicit DataTransmiter(HardwareSerial &serial);

    void begin();
    void send(const PackedPacket &packet);

private:
    HardwareSerial &_serial;
};
