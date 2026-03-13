#include "LedManager.h"
#include <esp_wifi.h>

// Flag to signal traffic from interrupt context
volatile bool g_wifiTrafficDetected = false;

// Promiscuous callback - MUST be in IRAM (Internal RAM) for speed/interrupt safety
void IRAM_ATTR wifi_promiscuous_cb(void* buf, wifi_promiscuous_pkt_type_t type) {
    // We only care about Data packets to represent "Communication"
    // This runs in ISR context, keep it extremely short!
    if (type == WIFI_PKT_DATA) {
        g_wifiTrafficDetected = true;
    }
}

void LedManager::begin() {
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LED_INACTIVE);

    // Setup Promiscuous Mode for Traffic Monitoring
    // Note: Promiscuous mode usually captures everything.
    // To avoid overloading, we filter for DATA packets only.
    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_DATA
    };
    esp_wifi_set_promiscuous_filter(&filter);
    
    // Enable promiscuous mode callback
    esp_wifi_set_promiscuous_rx_cb(&wifi_promiscuous_cb);
    
    // Enable promiscuous mode. 
    // Note: This must be done AFTER WiFi.begin() typically, or it might be reset.
    // However, calling it here is fine as long as we don't disable it later.
    // Ideally, this should be called after connection is established, 
    // but the ESP32 WiFi stack handles dynamic mode switching reasonably well.
    esp_wifi_set_promiscuous(true);
}

void LedManager::update() {
    // Check flag from ISR
    if (g_wifiTrafficDetected) {
        g_wifiTrafficDetected = false;
        triggerActivity();
    }
    
    // Non-blocking LED turn off
    if (ledState && (millis() > turnOffTime)) {
        ledState = false;
        digitalWrite(LED_PIN, LED_INACTIVE);
    }
}

void LedManager::triggerActivity() {
    // If LED is already on, extend the duration slightly
    if (ledState) {
        // Don't extend too much to allow blinking effect during high traffic
        if (millis() + 10 > turnOffTime) {
            turnOffTime = millis() + 10;
        }
    } else {
        ledState = true;
        digitalWrite(LED_PIN, LED_ACTIVE);
        turnOffTime = millis() + 10; // Very short flash 10ms for high speed data
    }
}

void LedManager::updateTrafficMonitor() {
    // Now handled by ISR callback
}
