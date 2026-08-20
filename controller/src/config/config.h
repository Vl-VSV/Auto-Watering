#pragma once

// ---- GPIO ----
#define PUMP_PIN 3
#define NODES_POWER_PIN 10
#define NODES_TX_PIN 21  // UART TX to node chain
#define NODES_RX_PIN 20  // unused (one-way link), reserved for HardwareSerial init

#define NODES_UART_BAUD 9600

// ---- Watering plan ----
#define MAX_NODES 16
#define MAX_PLANT_PROFILES 32

// ---- Config web portal ----
#define AP_SSID "Watering-Setup"
#define AP_PASSWORD "waterme123"  // WPA2 requires 8+ chars; phones remember it after first connect

// ---- Deep sleep ----
// How long Wi-Fi/config stays up after power-on before the first deep sleep.
#define WIFI_WINDOW_MS (7UL * 60UL * 1000UL)
