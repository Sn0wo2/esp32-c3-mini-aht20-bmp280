#pragma once
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <Wire.h>
#include "Config.h"
#include "I2cBusCoordinator.h"

struct SensorData {
    float temperature = 0.0;
    float humidity = 0.0;
    float pressure = 0.0;
};

class SensorManager {
public:
    explicit SensorManager(I2cBusCoordinator &coordinator);

    void begin();

    void update();

    SensorData getData() const { return data; }

private:
    Adafruit_AHTX0 aht;
    Adafruit_BMP280 bmp;
    bool ahtStatus = false;
    bool bmpStatus = false;
    bool ahtLastStatus = false;
    bool bmpLastStatus = false;
    bool ahtEverInit = false;
    bool bmpEverInit = false;
    int ahtErrorCount = 0;
    int bmpErrorCount = 0;
    unsigned long lastReadTime = 0;
    unsigned long lastScanTime = 0;
    const unsigned long READ_INTERVAL = 10;
    const unsigned long RESCAN_INTERVAL = 10000;
    const unsigned long PRESENCE_CHECK_INTERVAL = 500;
    unsigned long lastAhtErrorLog = 0;
    unsigned long lastBmpErrorLog = 0;
    unsigned long lastAhtPresenceCheck = 0;
    unsigned long lastBmpPresenceCheck = 0;
    SensorData data;
    I2cBusCoordinator &coordinator_;

    void scanAndInitSensors();

    void initAht();

    void initBmp();

    bool isDevicePresent(uint8_t addr) const;
};
