#include "NodeReceiver.h"

#include "ch32v00x_gpio.h"
#include "ch32v00x_rcc.h"
#include "ch32v00x_usart.h"
#include "config/config.h"

// Blocks until the UART hardware has a byte ready, then returns it.
// RXNE = "Receive Not Empty" — a status flag inside the USART peripheral
// that goes high the instant a full byte has arrived on the wire. Spinning
// on this flag (polling) is the simplest way to wait for data without
// interrupts — nothing fancy, just "wait here until there's something".
static uint8_t ReadByte(void) {
    while (USART_GetFlagStatus(USART1, USART_FLAG_RXNE) == RESET) {
    }
    return (uint8_t)USART_ReceiveData(USART1);
}

// Blocks until the UART transmitter is free, then queues a byte to send.
// TXE = "Transmit Empty" — goes high once the previous byte has been
// shifted out and the hardware is ready for the next one.
static void WriteByte(uint8_t b) {
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) {
    }
    USART_SendData(USART1, b);
}

void NodeReceiver_Init(void) {
    // Same clock-enable idea as in Pump.c: turn on GPIOD (for the pins)
    // and USART1 (the actual UART hardware block) before configuring them.
    // Re-enabling GPIOD here even though Pump_Init() may already have done
    // it is harmless — this just sets a bit that's already set.
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_USART1, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure = {0};

    // PD5 = TX. Mode "AF" (Alternate Function) hands this pin over to the
    // USART1 hardware block instead of leaving it under plain digitalWrite
    // control — the chip drives it automatically as bits go out.
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    // PD6 = RX. This is an input, not a Alternate-Function output — the
    // chip only listens here. "Floating" means no internal pull-up/down
    // resistor: fine for UART RX since the sender on the other end always
    // actively drives the line itself.
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    // The classic "8-N-1" UART framing, spelled out field by field instead
    // of one Arduino-style SERIAL_8N1 constant.
    USART_InitTypeDef USART_InitStructure = {0};
    USART_InitStructure.USART_BaudRate = UART_BAUD;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;  // 8 data bits
    USART_InitStructure.USART_StopBits = USART_StopBits_1;       // 1 stop bit
    USART_InitStructure.USART_Parity = USART_Parity_No;          // no parity check
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;  // no CTS/RTS
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;  // both directions

    USART_Init(USART1, &USART_InitStructure);  // apply the config
    USART_Cmd(USART1, ENABLE);                 // actually switch the peripheral on
}

uint16_t NodeReceiver_ReceiveAndForward(void) {
    // Wire format: [count (1 byte)] + count * [duration, big-endian (2 bytes)].
    // This node always owns the FIRST duration entry in the packet.
    uint8_t count = ReadByte();

    // Read our own duration's two bytes and reassemble them into one
    // 16-bit value. This is the exact reverse of how DataFormatter on the
    // master split the number apart (>> 8 and & 0xFF): shifting the high
    // byte left by 8 bits makes room, then OR-ing in the low byte merges
    // them back into a single uint16_t.
    uint8_t durationHigh = ReadByte();
    uint8_t durationLow = ReadByte();
    uint16_t ownDuration = ((uint16_t)durationHigh << 8) | durationLow;

    // We just consumed one entry (our own), so the packet going out to the
    // next node is one shorter. Send the new count first — it's the first
    // byte of the packet as far as the next node is concerned.
    uint8_t remaining = count - 1;
    WriteByte(remaining);

    // Forward everyone else's data unchanged. We never store the rest of
    // the packet in a buffer — each byte is read off RX and immediately
    // pushed out on TX, one at a time. That keeps RAM usage flat no matter
    // how many nodes are still left in the chain, which matters on a chip
    // with only 2KB of RAM total.
    for (uint8_t i = 0; i < remaining; i++) {
        WriteByte(ReadByte());  // duration high byte
        WriteByte(ReadByte());  // duration low byte
    }

    return ownDuration;
}
