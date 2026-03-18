#pragma once
#include <Arduino.h>
#include "Config.h"

class LedManager {
public:
    static void begin();

    void update();

    void triggerActivity();

private:
    unsigned long lastBlinkTime = 0;
    bool ledState = false;
    unsigned long turnOffTime = 0;

    uint32_t lastRxPackets = 0;
    uint32_t lastTxPackets = 0;

    static void updateTrafficMonitor();
};
