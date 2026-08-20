#pragma once

#include <Arduino.h>

// Debug logging over the native USB CDC (`Serial` — note that `Serial1` is
// the node chain UART and must never be used for logs).
//
// Everything compiles out when WATERING_DEBUG_LOG is undefined, so the
// release build pays nothing: no strings in flash, no USB CDC in setup().
// The flag is set in platformio.ini's build_flags.
//
// Each line is prefixed with millis() since boot, which is what makes the
// timing-sensitive parts of a cycle checkable from the log alone — pump
// on/off spacing, how long the chain stays powered after the pump stops.
#ifdef WATERING_DEBUG_LOG

// Waits (briefly) for the USB CDC host to attach. Without this the first
// few lines after boot are lost, which is exactly where the interesting
// ones are — the boot reason and the plan about to run.
inline void logBegin() {
    Serial.begin(115200);
    uint32_t start = millis();
    while (!Serial && millis() - start < 1500) {
        delay(10);
    }
    Serial.println();
}

#define LOG(fmt, ...) Serial.printf("[%8lu] " fmt "\n", millis(), ##__VA_ARGS__)

#else

inline void logBegin() {}
#define LOG(fmt, ...) ((void)0)

#endif
