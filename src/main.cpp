#include <Arduino.h>
#include <Wire.h>
#include "Config.h"
#include "SensorManager.h"
#include "WebManager.h"
#include "LedManager.h"
#include "DisplayManager.h"
#include "LogBus.h"
#include "I2cBusCoordinator.h"

I2cBusCoordinator busCoordinator(Config::I2C_SDA_PIN, Config::I2C_SCL_PIN);

DisplayManager displayManager(busCoordinator);
LedManager ledManager;
SensorManager sensorManager(busCoordinator);
WebManager webManager(sensorManager, ledManager);

void scanI2cBus() {
    busCoordinator.executeSensorOperation([]() {
        bool any = false;

        LogBus::push("----------");
        for (uint8_t addr = 1; addr < 127; ++addr) {
            Wire.beginTransmission(addr);
            if (Wire.endTransmission() == 0) {
                any = true;
                LogBus::push("i2c dev 0x" + String(addr, HEX));
            }
        }
        LogBus::push("----------");
        if (!any) {
            LogBus::push("No I2C devices found");
        }
    });
}

void setup() {
    setCpuFrequencyMhz(80);

    pinMode(Config::LED_PIN, OUTPUT);
    digitalWrite(Config::LED_PIN, Config::LED_INACTIVE);

    Serial.begin(Config::SERIAL_BAUD);
    delay(200);

    busCoordinator.initialize();

    // scanI2cBus();

    displayManager.begin();
    LogBus::setSink(DisplayManager::logSink);

    sensorManager.begin();
    webManager.begin();
    LedManager::begin();

    LogBus::push("System initialized and ready");
}

void loop() {
    webManager.update();
    ledManager.update();
    sensorManager.update();


    // scanI2cBus();

    displayManager.update(sensorManager.getData(), webManager.getLightState());

    delay(5);
}
