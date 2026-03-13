#pragma once
#include <Arduino.h>
#include "Config.h"

class LedManager {
public:
    void begin();
    void update();
    void triggerActivity(); // Call this when WiFi activity is detected if manual trigger is needed

private:
    unsigned long lastBlinkTime = 0;
    bool ledState = false;
    unsigned long turnOffTime = 0; // For one-shot blinks
    
    // For traffic monitoring
    uint32_t lastRxPackets = 0;
    uint32_t lastTxPackets = 0;
    
    void updateTrafficMonitor();
};
