#include "SensorManager.h"
#include <Wire.h>

void SensorManager::begin() {
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    if (aht.begin()) {
        ahtStatus = true;
    } else {
        Serial.println("AHT20 missing");
    }

    if (bmp.begin(0x76) || bmp.begin(0x77)) {
        bmpStatus = true;
        bmp.setSampling(Adafruit_BMP280::MODE_FORCED,
                        Adafruit_BMP280::SAMPLING_X2,
                        Adafruit_BMP280::SAMPLING_X16,
                        Adafruit_BMP280::FILTER_X16,
                        Adafruit_BMP280::STANDBY_MS_500);
    } else {
        Serial.println("BMP280 missing");
    }
}

void SensorManager::update() {
    unsigned long now = millis();
    if (now - lastReadTime > READ_INTERVAL) {
        lastReadTime = now;

        if (ahtStatus) {
            sensors_event_t humidity, temp;
            aht.getEvent(&humidity, &temp);
            data.temperature = temp.temperature;
            data.humidity = humidity.relative_humidity;
        }

        if (bmpStatus) {
            if (bmp.takeForcedMeasurement()) {
                data.pressure = bmp.readPressure() / 100.0F;
            }
        }
    }
}
