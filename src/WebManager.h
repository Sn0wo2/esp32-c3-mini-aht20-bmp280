#pragma once
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <RCSwitch.h>
#include "SensorManager.h"
#include "LedManager.h"

class WebManager {
public:
    WebManager(SensorManager &sensorMgr, LedManager &ledMgr);

    void begin();

    void update();

    void sendRF(unsigned long code);

    void setRfEnabled(bool enabled);

    bool getLightState() const { return lightState; }

    void toggleLightState();

    SensorData getSensorData() const;

    String getNetworkMode() const;

    String getNetworkIp() const;

private:
    AsyncWebServer server;
    Preferences prefs;
    RCSwitch rfSwitch;
    bool apMode = false;
    bool wifiConfigured = false;
    bool lightState = false;
    bool rfEnabled = false;

    // Dependencies
    SensorManager &sensorManager;
    LedManager &ledManager;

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
    bool staticFallbackLogged = false;
    unsigned long lastRetryAttempt = 0;

    void loadConfig();

    void startAccessPoint(const String &reason);

    void setupWifi(bool keepAp = false);

    void setupRoutes();

    static bool parseCidr(const String &cidr, IPAddress &ip, IPAddress &mask);

    static const char index_html[] PROGMEM;
};
