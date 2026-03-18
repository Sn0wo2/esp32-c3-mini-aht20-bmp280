#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "Config.h"

enum class DeviceType {
    SENSOR_DEVICE,
    DISPLAY_DEVICE
};

class I2cBusCoordinator {
public:
    explicit I2cBusCoordinator(int sdaPin, int sclPin);

    void initialize();

    template<typename Func>
    void executeSensorOperation(Func operation) {
        performOperation(DeviceType::SENSOR_DEVICE, I2C_FREQ, operation);
    }

    template<typename Func>
    void executeDisplayOperation(Func operation) {
        performOperation(DeviceType::DISPLAY_DEVICE, OLED_I2C_FREQ, operation);
    }

private:
    template<typename Func>
    void performOperation(const DeviceType device, const unsigned long freq, Func operation) {
        if (currentDevice_ != device && millis() - lastAccessTime_ < ACCESS_DELAY_MS) {
            delay(ACCESS_DELAY_MS);
        }

        Wire.setClock(freq);
        operation();

        currentDevice_ = device;
        lastAccessTime_ = millis();
    }

    int sdaPin_;
    int sclPin_;
    bool initialized_{false};

    DeviceType currentDevice_{DeviceType::SENSOR_DEVICE};
    unsigned long lastAccessTime_{0};
    static constexpr unsigned long ACCESS_DELAY_MS = 5;
};