#pragma once

#include <stdint.h>

// Drives the node's own pump/valve output.
void Pump_Init(void);
void Pump_SetOn(uint8_t on);
