#pragma once
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include "Config.h"

struct SensorData {
    float temperature = 0.0;
    float humidity = 0.0;
    float pressure = 0.0;
};

class SensorManager {
public:
    void begin();
    void update();
    SensorData getData() const { return data; }

private:
    Adafruit_AHTX0 aht;
    Adafruit_BMP280 bmp;
    bool ahtStatus = false;
    bool bmpStatus = false;
    unsigned long lastReadTime = 0;
    const unsigned long READ_INTERVAL = 2000;
    SensorData data;
};
