#include "Pump.h"

#include "ch32v00x_gpio.h"
#include "ch32v00x_rcc.h"
#include "config/config.h"

void Pump_Init(void) {
    // Every peripheral block (GPIO, UART, timers...) is powered off by
    // default to save energy. Before touching GPIO port D at all, we must
    // explicitly turn its clock on via the RCC (Reset and Clock Control)
    // block — this is the CH32V equivalent of what Arduino's pinMode()
    // hides from you.
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);

    // GPIO_InitTypeDef is just a config struct: fill in the fields, then
    // hand it to GPIO_Init() to apply everything at once. Zero-initialize
    // first so unset fields don't carry stale garbage from memory.
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    GPIO_InitStructure.GPIO_Pin = PUMP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;  // low speed is fine for a relay/MOSFET, keeps switching noise down
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;  // digital output, push-pull (actively drives both HIGH and LOW)
    GPIO_Init(PUMP_GPIO_PORT, &GPIO_InitStructure);

    Pump_SetOn(0);  // start with the pump off
}

void Pump_SetOn(uint8_t on) {
    if (on) {
        GPIO_SetBits(PUMP_GPIO_PORT, PUMP_GPIO_PIN);  // drive pin HIGH — same idea as digitalWrite(pin, HIGH)
    } else {
        GPIO_ResetBits(PUMP_GPIO_PORT, PUMP_GPIO_PIN);  // drive pin LOW
    }
}
