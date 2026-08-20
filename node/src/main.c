#include <ch32v00x.h>
#include <debug.h>

#include "NodeReceiver/NodeReceiver.h"
#include "Pump/Pump.h"

int main(void) {
    Delay_Init();
    NodeReceiver_Init();
    Pump_Init();

    while (1) {
        uint16_t durationSec = NodeReceiver_ReceiveAndForward();

        Pump_SetOn(1);
        Delay_Ms((uint32_t)durationSec * 1000);
        Pump_SetOn(0);
    }
}
