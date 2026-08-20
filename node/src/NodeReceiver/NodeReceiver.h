#pragma once

#include <stdint.h>

// Initializes USART1 (PD5 = TX, PD6 = RX) for the node chain link.
void NodeReceiver_Init(void);

// Blocks until a full packet header + this node's duration have arrived.
// Forwards the packet to the next node (count decremented by one, this
// node's duration bytes stripped out) and returns this node's own
// pump duration in seconds.
//
// Wire format: [count (1 byte)] + count * [duration, big-endian (2 bytes)].
// This node always consumes the first duration entry in the packet.
uint16_t NodeReceiver_ReceiveAndForward(void);
