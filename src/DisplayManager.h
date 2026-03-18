#pragma once
#include <U8g2lib.h>
#include <Arduino.h>
#include <Wire.h>
#include "Config.h"
#include "SensorManager.h"
#include "I2cBusCoordinator.h"

class DisplayManager {
public:
    explicit DisplayManager(I2cBusCoordinator &coordinator);

    void begin();

    void update(const SensorData &data, bool lightState);

    void addLog(const String &msg);

    static void logSink(const String &msg);

private:
    U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled;
    bool ready = false;
    String logs[6];
    unsigned long lastPresenceCheck = 0;
    const unsigned long PRESENCE_CHECK_INTERVAL = 500;
    bool lastPresenceState = false;

    I2cBusCoordinator &coordinator_;

    void render(float temp, float humi, float pres, bool light);

    bool isDisplayPresent() const;

    static DisplayManager *instance;
};
