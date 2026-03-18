#include "SensorManager.h"
#include <Wire.h>
#include "LogBus.h"

SensorManager::SensorManager(I2cBusCoordinator &coordinator)
    : coordinator_(coordinator) {
}

void SensorManager::begin() {
    scanAndInitSensors();
}

void SensorManager::scanAndInitSensors() {
    initAht();
    initBmp();
    lastScanTime = millis();
}

void SensorManager::initAht() {
    ahtStatus = false;
    coordinator_.executeSensorOperation([this] {
        if (aht.begin(&Wire)) {
            ahtStatus = true;
            ahtErrorCount = 0;
            if (!ahtEverInit || !ahtLastStatus) {
                LogBus::push("AHT20 sensor initialized");
            }
        } else {
            if (!ahtEverInit || ahtLastStatus) {
                LogBus::push("AHT20 sensor initialization failed");
            }
        }
    });
    ahtLastStatus = ahtStatus;
    ahtEverInit = true;
}

void SensorManager::initBmp() {
    bmpStatus = false;
    coordinator_.executeSensorOperation([this]() {
        if (bmp.begin(0x77)) {
            bmpStatus = true;
            bmpErrorCount = 0;
            bmp.setSampling(Adafruit_BMP280::MODE_FORCED,
                            Adafruit_BMP280::SAMPLING_X2,
                            Adafruit_BMP280::SAMPLING_X16,
                            Adafruit_BMP280::FILTER_X16,
                            Adafruit_BMP280::STANDBY_MS_500);
            if (!bmpEverInit || !bmpLastStatus) {
                LogBus::push("BMP280 sensor initialized");
            }
        } else {
            if (!bmpEverInit || bmpLastStatus) {
                LogBus::push("BMP280 sensor initialization failed");
            }
        }
    });
    bmpLastStatus = bmpStatus;
    bmpEverInit = true;
}

bool SensorManager::isDevicePresent(uint8_t addr) const {
    bool present = false;
    coordinator_.executeSensorOperation([&addr, &present]() {
        Wire.beginTransmission(addr);
        present = Wire.endTransmission() == 0;
    });
    return present;
}

void SensorManager::update() {
    const unsigned long now = millis();
    if (now - lastScanTime > RESCAN_INTERVAL) {
        scanAndInitSensors();
    }
    if (now - lastReadTime > READ_INTERVAL) {
        lastReadTime = now;

        if (!ahtStatus && now - lastAhtPresenceCheck > PRESENCE_CHECK_INTERVAL) {
            lastAhtPresenceCheck = now;
            if (isDevicePresent(0x38)) {
                initAht();
            }
        }

        if (ahtStatus) {
            coordinator_.executeSensorOperation([this, &now]() {
                sensors_event_t humidity;
                sensors_event_t temp;
                if (!aht.getEvent(&humidity, &temp)) {
                    if (now - lastAhtErrorLog > 10000) {
                        LogBus::push("AHT20 read error");
                        lastAhtErrorLog = now;
                    }
                    ahtErrorCount++;
                    if (ahtErrorCount >= 3 && isDevicePresent(0x38)) {
                        initAht();
                    }
                } else {
                    ahtErrorCount = 0;
                    if (!isnan(temp.temperature)) {
                        data.temperature = temp.temperature;
                    }
                    if (!isnan(humidity.relative_humidity)) {
                        data.humidity = humidity.relative_humidity;
                    }
                }
            });
        }

        if (!bmpStatus && now - lastBmpPresenceCheck > PRESENCE_CHECK_INTERVAL) {
            lastBmpPresenceCheck = now;
            if (isDevicePresent(0x76) || isDevicePresent(0x77)) {
                initBmp();
            }
        }

        if (bmpStatus) {
            coordinator_.executeSensorOperation([this, &now]() {
                if (!bmp.takeForcedMeasurement()) {
                    if (now - lastBmpErrorLog > 10000) {
                        LogBus::push("BMP280 measurement error");
                        lastBmpErrorLog = now;
                    }
                    bmpErrorCount++;
                    if (bmpErrorCount >= 3 && (isDevicePresent(0x76) || isDevicePresent(0x77))) {
                        initBmp();
                    }
                } else {
                    bmpErrorCount = 0;
                    const float p = bmp.readPressure() / 100.0F;
                    if (!isnan(p) && p > 100.0F) {
                        data.pressure = p;
                    }
                }
            });
        }

        static float lastLoggedTemp = 0.0f;
        static float lastLoggedHumi = 0.0f;
        static float lastLoggedPres = 0.0f;

        const float tempChange = abs(data.temperature - lastLoggedTemp);
        const float humiChange = abs(data.humidity - lastLoggedHumi);
        const float presChange = abs(data.pressure - lastLoggedPres);

        if (tempChange > 0.5f || humiChange > 1.0f || presChange > 2.0f) {
            lastLoggedTemp = data.temperature;
            lastLoggedHumi = data.humidity;
            lastLoggedPres = data.pressure;
        }
    }
}
