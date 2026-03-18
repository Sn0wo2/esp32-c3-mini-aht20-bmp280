#pragma once
#include <Arduino.h>

#ifndef LED_PIN_VALUE
#define LED_PIN_VALUE 8
#endif

#ifndef I2C_SDA_PIN_VALUE
#define I2C_SDA_PIN_VALUE 21
#endif

#ifndef I2C_SCL_PIN_VALUE
#define I2C_SCL_PIN_VALUE 20
#endif

#ifndef I2C_FREQ_VALUE
#define I2C_FREQ_VALUE 1000000
#endif

#ifndef RF_TRANSMITTER_PIN_VALUE
#define RF_TRANSMITTER_PIN_VALUE 1
#endif

#ifndef OLED_SDA_PIN_VALUE
#define OLED_SDA_PIN_VALUE 21
#endif

#ifndef OLED_SCL_PIN_VALUE
#define OLED_SCL_PIN_VALUE 20
#endif

#ifndef OLED_SCREEN_WIDTH_VALUE
#define OLED_SCREEN_WIDTH_VALUE 128
#endif

#ifndef OLED_SCREEN_HEIGHT_VALUE
#define OLED_SCREEN_HEIGHT_VALUE 64
#endif

#ifndef OLED_I2C_FREQ_VALUE
#define OLED_I2C_FREQ_VALUE 400000
#endif

#ifndef OLED_I2C_ADDRESS_VALUE
#define OLED_I2C_ADDRESS_VALUE 0x3C
#endif

#ifndef WIFI_SSID_VALUE
#define WIFI_SSID_VALUE "DEFAULT_SSID"
#endif

#ifndef WIFI_PASS_VALUE
#define WIFI_PASS_VALUE "DEFAULT_PASSWORD"
#endif

#ifndef WIFI_FORCE_AP_ONLY_VALUE
#define WIFI_FORCE_AP_ONLY_VALUE 0
#endif

#ifndef WIFI_AP_SSID_VALUE
#define WIFI_AP_SSID_VALUE "C3-AP"
#endif

#ifndef WIFI_AP_PASS_VALUE
#define WIFI_AP_PASS_VALUE "12345678"
#endif


#ifndef SERIAL_BAUD_VALUE
#define SERIAL_BAUD_VALUE 115200
#endif


class Config {
public:
    static constexpr int LED_ACTIVE = LOW;
    static constexpr int LED_INACTIVE = HIGH;

    static constexpr int LED_PIN = LED_PIN_VALUE;

    static constexpr int I2C_SDA_PIN = I2C_SDA_PIN_VALUE;
    static constexpr int I2C_SCL_PIN = I2C_SCL_PIN_VALUE;
    static constexpr int I2C_FREQ = I2C_FREQ_VALUE;

    static constexpr int RF_TRANSMITTER_PIN = RF_TRANSMITTER_PIN_VALUE;

    static constexpr int OLED_SDA_PIN = OLED_SDA_PIN_VALUE;
    static constexpr int OLED_SCL_PIN = OLED_SCL_PIN_VALUE;

    static constexpr int OLED_SCREEN_WIDTH = OLED_SCREEN_WIDTH_VALUE;
    static constexpr int OLED_SCREEN_HEIGHT = OLED_SCREEN_HEIGHT_VALUE;
    static constexpr int OLED_I2C_FREQ = OLED_I2C_FREQ_VALUE;
    static constexpr int OLED_I2C_ADDRESS = OLED_I2C_ADDRESS_VALUE;

    static constexpr auto WIFI_SSID = WIFI_SSID_VALUE;
    static constexpr auto WIFI_PASS = WIFI_PASS_VALUE;

    static constexpr bool WIFI_FORCE_AP_ONLY = WIFI_FORCE_AP_ONLY_VALUE;
    static constexpr auto WIFI_AP_SSID = WIFI_AP_SSID_VALUE;
    static constexpr auto WIFI_AP_PASS = WIFI_AP_PASS_VALUE;
    static constexpr int SERIAL_BAUD = SERIAL_BAUD_VALUE;
};
