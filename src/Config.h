#pragma once
#include <Arduino.h>

// WiFi Configuration
#define WIFI_SSID "Ciallo"
#define WIFI_PASS "0D000721!"

// Static IP Configuration
// Note: IPAddress objects are defined in main.cpp using these values if needed,
// or we can just use the values directly there.
// Keeping them here for reference or future expansion if we want to parse them.

// Hardware Pin Definitions
#define I2C_SDA_PIN 4
#define I2C_SCL_PIN 5
#define LED_PIN 8

// LED Logic Levels (C3 SuperMini: LOW = On)
#define LED_ACTIVE LOW
#define LED_INACTIVE HIGH

// System Settings
#define SERIAL_BAUD 115200
