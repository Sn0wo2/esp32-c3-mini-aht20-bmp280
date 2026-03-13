#include <Arduino.h>
#include "Config.h"
#include "SensorManager.h"
#include "WebManager.h"
#include "LedManager.h"

// Managers
LedManager ledManager;
SensorManager sensorManager;
WebManager webManager(sensorManager, ledManager);

void setup() {
    // Optimization: Lower CPU Frequency to 80MHz to save power
    setCpuFrequencyMhz(80);

    Serial.begin(SERIAL_BAUD);
    
    // Initialize Subsystems
    sensorManager.begin();
    webManager.begin(); // WiFi and Server
    
    // Initialize LED Manager LAST to ensure Promiscuous mode is set AFTER WiFi init
    ledManager.begin();

    // Optimization: Ensure WiFi Power Saving is active
    WiFi.setSleep(true);
}

void loop() {
    sensorManager.update();
    ledManager.update();
    webManager.update(); 
    
    delay(10); 
}
