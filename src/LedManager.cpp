#include "LedManager.h"
#include <esp_wifi.h>

volatile bool g_wifiTrafficDetected = false;

void IRAM_ATTR wifi_promiscuous_cb(void *buf, const wifi_promiscuous_pkt_type_t type) {
    if (type == WIFI_PKT_DATA) {
        g_wifiTrafficDetected = true;
    }
}

void LedManager::begin() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LED_INACTIVE);

    esp_wifi_set_promiscuous(false);
}

void LedManager::update() {
    if (g_wifiTrafficDetected) {
        g_wifiTrafficDetected = false;
        triggerActivity();
    }

    if (ledState && (millis() > turnOffTime)) {
        ledState = false;
        digitalWrite(LED_PIN, LED_INACTIVE);
    }
}

void LedManager::triggerActivity() {
    if (ledState) {
        if (millis() + 10 > turnOffTime) {
            turnOffTime = millis() + 10;
        }
    } else {
        ledState = true;
        digitalWrite(LED_PIN, LED_ACTIVE);
        turnOffTime = millis() + 10;
    }
}

void LedManager::updateTrafficMonitor() {
}
