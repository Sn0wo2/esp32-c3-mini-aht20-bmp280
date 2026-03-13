#pragma once
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "Config.h"
#include "SensorManager.h"
#include "LedManager.h"

class WebManager {
public:
    WebManager(SensorManager& sensorMgr, LedManager& ledMgr);
    void begin();
    void update();
    
private:
    AsyncWebServer server;
    Preferences prefs;
    
    // Dependencies
    SensorManager& sensorManager;
    LedManager& ledManager;
    
    // WiFi Credentials
    String wifi_ssid;
    String wifi_pass;
    
    // Static IP Config
    bool use_dhcp = false;
    String static_ip;
    String static_gateway;
    String static_dns;
    
    unsigned long lastWifiCheck = 0;
    bool isConnecting = false;
    
    // We keep track of the LED mode locally or query LedManager?
    // User task says: "根据WIFI数据包闪烁...其他时候LED常闭"
    // This implies the old "Mode" selection (On/Off/TempSync) is obsolete.
    // The LED is NOW purely a Status/Activity indicator.
    // So we remove the mode selection logic from Web UI.

    void loadConfig();
    void setupWifi();
    void setupRoutes();
    
    bool parseCidr(String cidr, IPAddress& ip, IPAddress& mask);

    static const char index_html[] PROGMEM;
};
