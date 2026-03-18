#include "WebManager.h"
#include "Config.h"
#include "LogBus.h"
#include "LogConfig.h"
#include <esp_wifi.h>

const char WebManager::index_html[] PROGMEM = R"rawliteral(
<!doctype html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>
<title>C3 Remote</title>
<style>
:root{--bg:#f0f2f5;--card:#ffffff;--text:#1d1d1f;--primary:#0071e3;--danger:#ff3b30;--success:#34c759}
body{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;background:var(--bg);margin:0;padding:20px;color:var(--text)}
.card{background:var(--card);border-radius:18px;padding:20px;margin-bottom:16px;box-shadow:0 8px 30px rgba(0,0,0,0.04);transition:transform 0.2s}
.row{display:flex;gap:12px}.val{font-size:32px;font-weight:600;letter-spacing:-1px}.unit{font-size:14px;color:#86868b;margin-left:4px}
.label{font-size:12px;font-weight:600;color:#86868b;text-transform:uppercase;margin-bottom:8px}
button{width:100%;border:0;border-radius:12px;padding:14px;font-size:15px;font-weight:600;cursor:pointer;transition:opacity 0.2s}
button:active{opacity:0.7}.rf{background:var(--danger);color:#fff}.sync{background:var(--success);color:#fff}
input{width:100%;padding:12px;border:1px solid #d2d2d7;border-radius:10px;margin-bottom:10px;box-sizing:border-box;font-size:14px}
#st{display:none}.status{display:flex;justify-content:space-between;align-items:center;font-size:14px}
</style>
<script>
const api=(u)=>fetch(u).then(r=>r.json());
function pull(){
  api('/v1/payload').then(d=>{
    document.getElementById('t').innerText=d.t;
    document.getElementById('h').innerText=d.h;
    document.getElementById('p').innerText=d.p;
    document.getElementById('m').innerText=d.netMode;
    document.getElementById('ip_addr').innerText='IP: '+d.ip;
    document.getElementById('mac_addr').innerText='MAC: '+d.mac;
    document.getElementById('l').innerText=d.light;
  })
}
function rf_send(){api('/v1/rf-send').then(d=>pull())}
function sync_light(){api('/v1/light-sync').then(d=>pull())}
function save_wifi(){
  const s=document.getElementById('ssid').value, p=document.getElementById('pass').value, d=document.getElementById('dhcp').checked;
  let u=`/v1/wifi?ssid=${encodeURIComponent(s)}&dhcp=${d?1:0}`;
  if(!p.includes('*')) u+=`&pass=${encodeURIComponent(p)}`;
  if(!d) u+=`&ip=${encodeURIComponent(document.getElementById('ip').value)}&gateway=${encodeURIComponent(document.getElementById('gateway').value)}&dns=${encodeURIComponent(document.getElementById('dns').value)}`;
  api(u).then(d=>alert(d.msg));
}
window.onload=()=>{
  pull();setInterval(pull,2000);
  fetch('/v1/wifi-config').then(r=>r.json()).then(d=>{
    document.getElementById('ssid').value=d.ssid;
    document.getElementById('pass').value=d.pass;
    document.getElementById('dhcp').checked=d.dhcp;
    document.getElementById('st').style.display=d.dhcp?'none':'block';
  });
  document.getElementById('dhcp').onchange=(e)=>document.getElementById('st').style.display=e.target.checked?'none':'block';
}
</script></head><body>
<div class='card'><div class='label'>Network Status</div><div class='status'><span id='m'>--</span><span id='l' style='font-weight:600'>--</span></div><div class='status' style='margin-top:6px'><span id='ip_addr'>--</span><span id='mac_addr'>--</span></div></div>
<div class='row'>
<div class='card' style='flex:1'><div class='label'>Temperature</div><div><span id='t' class='val'>--</span><span class='unit'>°C</span></div></div>
<div class='card' style='flex:1'><div class='label'>Humidity</div><div><span id='h' class='val'>--</span><span class='unit'>%</span></div></div>
</div>
<div class='card'><div class='label'>Pressure</div><div><span id='p' class='val'>--</span><span class='unit'>hPa</span></div></div>
<div class='row' style='margin-bottom:16px'>
<button class='rf' onclick='rf_send()'>Send RF Code</button>
<button class='sync' onclick='sync_light()'>Sync Light</button>
</div>
<div class='card'><div class='label'>WiFi Settings</div><input id='ssid' placeholder='SSID'><input id='pass' type='password' placeholder='Password'><label style='font-size:14px;display:block;margin:10px 0'><input id='dhcp' type='checkbox'> Use DHCP</label><div id='st'><input id='ip' placeholder='IP Address'><input id='gateway' placeholder='Gateway'><input id='dns' placeholder='DNS Server'></div><button class='sync' style='background:var(--primary)' onclick='save_wifi()'>Save Configuration</button></div>
</body></html>
)rawliteral";

WebManager::WebManager(SensorManager &sensorMgr, LedManager &ledMgr)
    : server(80), sensorManager(sensorMgr), ledManager(ledMgr) {
}

void WebManager::begin() {
    prefs.begin("app_config", false);
    loadConfig();
    lightState = prefs.getBool("light", false);
    setRfEnabled(true);

    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);

    setupRoutes();
    if (WIFI_FORCE_AP_ONLY) {
        startAccessPoint("force");
    }
}

void WebManager::setRfEnabled(const bool enabled) {
    rfEnabled = enabled;
    if (!rfEnabled) return;
    rfSwitch.enableTransmit(Config::RF_TRANSMITTER_PIN);
    rfSwitch.setProtocol(1);
    rfSwitch.setPulseLength(405);
    rfSwitch.setRepeatTransmit(15);
}

void WebManager::loadConfig() {
    wifi_ssid = prefs.getString("ssid", Config::WIFI_SSID);
    wifi_pass = prefs.getString("pass", Config::WIFI_PASS);
    use_dhcp = prefs.getBool("dhcp", true);
    static_ip = prefs.getString("ip", "192.168.23.250/24");
    static_gateway = prefs.getString("gw", "192.168.23.1");
    static_dns = prefs.getString("dns", "223.5.5.5");
    staticFallbackLogged = false;

    wifiConfigured = !wifi_ssid.isEmpty() && wifi_ssid != "DEFAULT_SSID";
    if (WIFI_FORCE_AP_ONLY) {
        wifiConfigured = false;
    }
}

void WebManager::startAccessPoint(const String &reason) {
    if (apMode) return;

    apMode = true;
    isConnecting = false;
    lastWifiCheck = millis();

    server.end();
    LogBus::push("AP start: " + reason);

    WiFi.softAPdisconnect(true);
    WiFi.disconnect(true, true);
    WiFiClass::mode(WIFI_OFF);
    delay(200);

    WiFiClass::mode(WIFI_AP);
    WiFi.setSleep(false);
    WiFi.setTxPower(WIFI_POWER_11dBm);
    delay(100);

    const IPAddress localIP(192, 168, 4, 1);
    const IPAddress gateway(192, 168, 4, 1);
    const IPAddress subnet(255, 255, 255, 0);
    WiFi.softAPConfig(localIP, gateway, subnet);

    const char *ssid = WIFI_AP_SSID;
    const char *pass = WIFI_AP_PASS;
    if (pass && strlen(pass) > 0 && strlen(pass) < 8) {
        LogBus::push("AP password too short, using open AP");
        pass = nullptr;
    }

    const bool started = WiFi.softAP(ssid, pass, 6, 0, 4);
    if (!started) {
        apMode = false;
        LogBus::push("AP start failed");
        return;
    }

    esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT40);
    delay(300);
    LogBus::push("AP up: " + String(ssid));
    LogBus::push("AP IP: " + WiFi.softAPIP().toString());
    LogBus::push("WiFi mode: " + String(WiFiClass::getMode()));
    server.begin();
}

void WebManager::setupWifi(bool keepAp) {
    if (!wifiConfigured) {
        startAccessPoint("No configuration found");
        return;
    }

    if (keepAp) {
        WiFiClass::mode(WIFI_AP_STA);
    } else {
        WiFiClass::mode(WIFI_STA);
    }
    WiFi.disconnect(true);
    delay(200);
    WiFi.setSleep(false);

    if (!use_dhcp) {
        IPAddress ip;
        IPAddress mask;
        IPAddress gw;
        IPAddress dns;
        if (parseCidr(static_ip, ip, mask) && gw.fromString(static_gateway) && dns.fromString(static_dns)) {
            WiFi.config(ip, gw, mask, dns);
        } else {
            if (!staticFallbackLogged) {
                LogBus::push("Static IP invalid, fallback DHCP");
                staticFallbackLogged = true;
            }
            use_dhcp = true;
        }
    }

    WiFi.setTxPower(WIFI_POWER_11dBm);
    esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20);
    WiFi.begin(wifi_ssid.c_str(), wifi_pass.c_str());
    isConnecting = true;
    if (!keepAp) {
        apMode = false;
    }
    lastWifiCheck = millis();
    LogBus::push("Connecting: " + wifi_ssid);
}

void WebManager::update() {
    const uint32_t now = millis();
    const wl_status_t s = WiFiClass::status();

    if (WIFI_FORCE_AP_ONLY) return;

    if (isConnecting) {
        if (s == WL_CONNECTED) {
            isConnecting = false;
            lastWifiCheck = now;
            LogBus::push("WiFi Connected: " + WiFi.localIP().toString());
            server.begin();
        } else if (s == WL_CONNECT_FAILED || s == WL_NO_SSID_AVAIL || now - lastWifiCheck > 20000) {
            if (apMode) {
                isConnecting = false;
                lastRetryAttempt = now;
            } else {
                startAccessPoint("STA connect failed");
            }
        }
        return;
    }

    if (s != WL_CONNECTED && now - lastWifiCheck > 30000) {
        lastWifiCheck = now;
        setupWifi(apMode);
    }
}

void WebManager::setupRoutes() {
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) { request->send(200, "text/html", index_html); });

    server.on("/v1/payload", HTTP_GET, [this](AsyncWebServerRequest *request) {
        SensorData d = sensorManager.getData();
        JsonDocument doc;
        doc["t"] = round(d.temperature * 10) / 10.0f;
        doc["h"] = round(d.humidity * 10) / 10.0f;
        doc["p"] = round(d.pressure * 10) / 10.0f;
        doc["netMode"] = getNetworkMode();
        doc["ip"] = getNetworkIp();
        doc["mac"] = WiFi.macAddress();
        doc["light"] = lightState ? "ON" : "OFF";
        String out;
        serializeJson(doc, out);
        request->send(200, "application/json", out);
    });

    server.on("/v1/rf-send", HTTP_GET, [this](AsyncWebServerRequest *request) {
        sendRF(0xC44403);
        toggleLightState();
        JsonDocument doc;
        doc["status"] = "ok";
        doc["msg"] = "RF Sent";
        doc["light"] = lightState;
        String out;
        serializeJson(doc, out);
        request->send(200, "application/json", out);
    });

    server.on("/v1/light-sync", HTTP_GET, [this](AsyncWebServerRequest *request) {
        toggleLightState();
        request->send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Light Synced\"}");
    });

    server.on("/v1/wifi-config", HTTP_GET, [this](AsyncWebServerRequest *request) {
        JsonDocument doc;
        doc["ssid"] = wifi_ssid;
        String masked;
        for (unsigned int i = 0; i < wifi_pass.length(); ++i) masked += "*";
        doc["pass"] = masked;
        doc["dhcp"] = use_dhcp;
        doc["ip"] = static_ip;
        doc["gateway"] = static_gateway;
        doc["dns"] = static_dns;
        String out;
        serializeJson(doc, out);
        request->send(200, "application/json", out);
    });

    server.on("/v1/wifi", HTTP_GET, [this](AsyncWebServerRequest *request) {
        bool changed = false;
        if (request->hasParam("ssid")) {
            prefs.putString("ssid", request->getParam("ssid")->value());
            changed = true;
        }
        if (request->hasParam("pass")) {
            String p = request->getParam("pass")->value();
            if (!p.isEmpty() && !p.startsWith("*")) {
                prefs.putString("pass", p);
                changed = true;
            }
        }
        if (request->hasParam("dhcp")) {
            prefs.putBool("dhcp", request->getParam("dhcp")->value() == "1");
            changed = true;
        }
        if (request->hasParam("ip")) {
            prefs.putString("ip", request->getParam("ip")->value());
            changed = true;
        }
        if (request->hasParam("gateway")) {
            prefs.putString("gw", request->getParam("gateway")->value());
            changed = true;
        }
        if (request->hasParam("dns")) {
            prefs.putString("dns", request->getParam("dns")->value());
            changed = true;
        }
        if (changed) {
            request->send(200, "application/json", "{\"status\":\"ok\",\"msg\":\"Saved, rebooting...\"}");
            delay(500);
            ESP.restart();
        } else {
            request->send(200, "application/json", "{\"status\":\"error\",\"msg\":\"No changes detected\"}");
        }
    });
}

void WebManager::sendRF(unsigned long code) {
    if (!rfEnabled) return;
    rfSwitch.send(code, 24);
    LogBus::push("RF TX: 0x" + String(code, HEX));
}

void WebManager::toggleLightState() {
    lightState = !lightState;
    prefs.putBool("light", lightState);
    LogBus::push(lightState ? "Light ON" : "Light OFF");
}

bool WebManager::parseCidr(const String &cidr, IPAddress &ip, IPAddress &mask) {
    const int slash = cidr.indexOf('/');
    if (slash < 0 || !ip.fromString(cidr.substring(0, slash))) return false;
    int bits = cidr.substring(slash + 1).toInt();
    if (bits < 0 || bits > 32) return false;
    uint8_t m[4];
    for (unsigned char &i: m) {
        if (bits >= 8) {
            i = 255;
            bits -= 8;
        } else if (bits > 0) {
            i = (uint8_t) (255 << (8 - bits));
            bits = 0;
        } else { i = 0; }
    }
    mask = IPAddress(m[0], m[1], m[2], m[3]);
    return true;
}

SensorData WebManager::getSensorData() const { return sensorManager.getData(); }

String WebManager::getNetworkMode() const {
    if (apMode && WiFiClass::status() == WL_CONNECTED) return "AP+STA";
    return apMode ? "AP" : (WiFiClass::status() == WL_CONNECTED ? "STA" : "JOIN");
}

String WebManager::getNetworkIp() const {
    if (WiFiClass::status() == WL_CONNECTED) return WiFi.localIP().toString();
    return apMode ? "192.168.4.1" : "0.0.0.0";
}
