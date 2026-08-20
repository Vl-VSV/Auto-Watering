#pragma once

// ---- GPIO ----
// USART1 pins are fixed in hardware to PD5 (TX) / PD6 (RX) on CH32V003 —
// they're wired directly to the USART1 peripheral, not chosen in code.
#define PUMP_GPIO_PORT GPIOD     // GPIO port letter the pump pin lives on
#define PUMP_GPIO_PIN  GPIO_Pin_3  // pump output = PD3

#define UART_BAUD 9600
