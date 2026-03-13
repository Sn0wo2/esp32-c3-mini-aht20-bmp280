#include "WebManager.h"

// HTML Content
const char WebManager::index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang='en'>
<head>
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no'>
<title>ESP32 Controller</title>
<style>
  :root { --bg: #F2F2F7; --card: #FFFFFF; --text: #000; --sub: #8E8E93; --blue: #007AFF; --track: #7676801f; }
  body { font-family: -apple-system, BlinkMacSystemFont, sans-serif; background: var(--bg); color: var(--text); margin: 0; padding: 20px; -webkit-tap-highlight-color: transparent; }
  .container { max-width: 480px; margin: 0 auto; }
  h1 { font-size: 28px; font-weight: 700; margin-bottom: 20px; }
  .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 15px; margin-bottom: 15px; }
  .card { background: var(--card); border-radius: 20px; padding: 20px; box-shadow: 0 4px 20px rgba(0,0,0,0.03); }
  .title { font-size: 13px; font-weight: 600; text-transform: uppercase; color: var(--sub); margin-bottom: 8px; }
  .val-box { display: flex; align-items: baseline; }
  .val { font-size: 32px; font-weight: 600; letter-spacing: -0.5px; }
  .unit { font-size: 15px; font-weight: 500; color: var(--sub); margin-left: 4px; }
  input { width: 100%; padding: 10px; margin-bottom: 10px; border: 1px solid #ccc; border-radius: 8px; box-sizing: border-box; }
  .checkbox-container { display: flex; align-items: center; margin-bottom: 10px; }
  .checkbox-container input { width: auto; margin-right: 10px; margin-bottom: 0; }
  button.save { background: var(--blue); color: white; border: none; padding: 10px 20px; border-radius: 8px; width: 100%; font-weight: 600; cursor: pointer; }
  #static-fields { display: none; margin-top: 10px; padding-top: 10px; border-top: 1px solid var(--track); }
  .input-label { font-size: 12px; color: var(--sub); margin-bottom: 4px; display: block;}
</style>
<script>
  function update() {
    fetch('/v1/payload')
      .then(r => r.json())
      .then(d => {
        document.getElementById('t').innerText = d.t;
        document.getElementById('h').innerText = d.h;
        document.getElementById('p').innerText = d.p;
      });
  }
  
  function loadWifiConfig() {
      fetch('/v1/wifi-config')
        .then(r => r.json())
        .then(d => {
            document.getElementById('ssid').value = d.ssid;
            document.getElementById('pass').value = d.pass;
            document.getElementById('dhcp').checked = d.dhcp;
            document.getElementById('ip').value = d.ip;
            document.getElementById('gateway').value = d.gateway;
            document.getElementById('dns').value = d.dns;
            toggleStaticFields();
        });
  }
  
  function toggleStaticFields() {
      const dhcp = document.getElementById('dhcp').checked;
      const fields = document.getElementById('static-fields');
      fields.style.display = dhcp ? 'none' : 'block';
  }

  function saveWifi() {
      const ssid = document.getElementById('ssid').value;
      const pass = document.getElementById('pass').value;
      const dhcp = document.getElementById('dhcp').checked ? '1' : '0';
      const ip = document.getElementById('ip').value;
      const gateway = document.getElementById('gateway').value;
      const dns = document.getElementById('dns').value;
      
      let url = '/v1/wifi?ssid=' + encodeURIComponent(ssid) + '&dhcp=' + dhcp;
      if (!pass.includes('*')) url += '&pass=' + encodeURIComponent(pass);
      
      if (dhcp === '0') {
          url += '&ip=' + encodeURIComponent(ip);
          url += '&gateway=' + encodeURIComponent(gateway);
          url += '&dns=' + encodeURIComponent(dns);
      }
      
      fetch(url)
        .then(r => r.text())
        .then(t => alert(t));
  }

  setInterval(update, 2000);
  window.onload = function() {
      update();
      loadWifiConfig();
  };
</script>
</head>
<body>
<div class='container'>
  <h1>Environment</h1>
  <div class='grid'>
    <div class='card'>
      <div class='title'>Temperature</div>
      <div class='val-box'><span id='t' class='val'>--</span><span class='unit'>°C</span></div>
    </div>
    <div class='card'>
      <div class='title'>Humidity</div>
      <div class='val-box'><span id='h' class='val'>--</span><span class='unit'>%</span></div>
    </div>
  </div>
  <div class='card' style='margin-bottom: 20px;'>
    <div class='title'>Pressure</div>
    <div class='val-box'><span id='p' class='val'>--</span><span class='unit'>hPa</span></div>
  </div>
  
  <div class='card'>
      <div class='title'>WiFi Config</div>
      <input type="text" id="ssid" placeholder="SSID">
      <input type="password" id="pass" placeholder="Password">
      <div class="checkbox-container">
        <input type="checkbox" id="dhcp" onchange="toggleStaticFields()">
        <label for="dhcp">Enable DHCP</label>
      </div>
      
      <div id="static-fields">
          <label class="input-label">IP / CIDR (e.g. 192.168.1.100/24)</label>
          <input type="text" id="ip" placeholder="192.168.1.100/24">
          
          <label class="input-label">Gateway</label>
          <input type="text" id="gateway" placeholder="192.168.1.1">
          
          <label class="input-label">DNS</label>
          <input type="text" id="dns" placeholder="8.8.8.8">
      </div>
      
      <button class="save" onclick="saveWifi()">Save & Reboot</button>
  </div>
</div>
</body>
</html>
)rawliteral";

WebManager::WebManager(SensorManager& sensorMgr, LedManager& ledMgr) 
    : server(80), sensorManager(sensorMgr), ledManager(ledMgr) {}

void WebManager::begin() {
    prefs.begin("app_config", false);
    loadConfig();

    Serial.printf("\n[BOOT] Loaded WiFi SSID: %s\n", wifi_ssid.c_str());

    setupWifi();
    setupRoutes();
    server.begin();
}

void WebManager::loadConfig() {
    wifi_ssid = prefs.getString("ssid", "Ciallo"); 
    wifi_pass = prefs.getString("pass", "0D000721!"); 
    use_dhcp = prefs.getBool("dhcp", false);
    static_ip = prefs.getString("ip", "192.168.23.250/24");
    static_gateway = prefs.getString("gw", "192.168.23.1");
    static_dns = prefs.getString("dns", "223.5.5.5");
}

bool WebManager::parseCidr(String cidr, IPAddress& ip, IPAddress& mask) {
    int slashIndex = cidr.indexOf('/');
    if (slashIndex == -1) return false;
    
    String ipStr = cidr.substring(0, slashIndex);
    String subnetStr = cidr.substring(slashIndex + 1);
    
    if (!ip.fromString(ipStr)) return false;
    
    int subnetBits = subnetStr.toInt();
    if (subnetBits < 0 || subnetBits > 32) return false;
    
    byte m[4];
    for (int i = 0; i < 4; i++) {
        if (subnetBits >= 8) {
            m[i] = 255;
            subnetBits -= 8;
        } else if (subnetBits > 0) {
            m[i] = (byte)(255 << (8 - subnetBits));
            subnetBits = 0;
        } else {
            m[i] = 0;
        }
    }
    mask = IPAddress(m[0], m[1], m[2], m[3]);
    return true;
}

void WebManager::setupWifi() {
    if (!use_dhcp) {
        IPAddress ip, mask, gw, dns;
        if (parseCidr(static_ip, ip, mask)) {
            gw.fromString(static_gateway);
            dns.fromString(static_dns);
            if (!WiFi.config(ip, gw, mask, dns)) {
                Serial.println("[WIFI] STA Failed to configure (Bad params?)");
            }
        } else {
            Serial.println("[WIFI] Failed to parse Static IP: " + static_ip);
        }
    } else {
        Serial.println("[WIFI] Using DHCP");
    }

    if (wifi_ssid.length() > 0) {
        WiFi.begin(wifi_ssid.c_str(), wifi_pass.c_str());
        Serial.print("[WIFI] Connecting to " + wifi_ssid);
        isConnecting = true;
        lastWifiCheck = millis();
    }
}

void WebManager::update() {
    unsigned long now = millis();
    if (isConnecting) {
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("\n[WIFI] Connected: " + WiFi.localIP().toString());
            isConnecting = false;
        } else if (now - lastWifiCheck > 10000) {
            Serial.println("\n[WIFI] Connect Timeout");
            isConnecting = false;
        }
    } else {
        if (WiFi.status() != WL_CONNECTED && (now - lastWifiCheck > 30000)) {
            Serial.println("\n[WIFI] Reconnecting...");
            WiFi.disconnect();
            WiFi.begin(wifi_ssid.c_str(), wifi_pass.c_str());
            isConnecting = true;
            lastWifiCheck = now;
        }
    }
}

void WebManager::setupRoutes() {
    server.on("/", HTTP_GET, [this](AsyncWebServerRequest *request) {
        ledManager.triggerActivity(); // Trigger LED on web access
        request->send(200, "text/html", index_html);
    });

    server.on("/v1/payload", HTTP_GET, [this](AsyncWebServerRequest *request) {
        // Use sensorManager to get data
        SensorData data = sensorManager.getData();
        JsonDocument doc;
        doc["t"] = round(data.temperature * 10) / 10.0;
        doc["h"] = round(data.humidity * 10) / 10.0;
        doc["p"] = round(data.pressure * 10) / 10.0;
        
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
        ledManager.triggerActivity();
    });

    server.on("/v1/wifi-config", HTTP_GET, [this](AsyncWebServerRequest *request) {
        JsonDocument doc;
        doc["ssid"] = wifi_ssid;
        String maskedPass = "";
        for(int i=0; i<wifi_pass.length(); i++) maskedPass += "*";
        doc["pass"] = maskedPass;
        doc["dhcp"] = use_dhcp;
        doc["ip"] = static_ip;
        doc["gateway"] = static_gateway;
        doc["dns"] = static_dns;
        
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
        ledManager.triggerActivity();
    });

    server.on("/v1/wifi", HTTP_GET, [this](AsyncWebServerRequest *request) {
        bool shouldReboot = false;
        if (request->hasParam("ssid")) {
            String ssid = request->getParam("ssid")->value();
            if (ssid.length() > 0) {
                prefs.putString("ssid", ssid);
                shouldReboot = true;
            }
        }
        if (request->hasParam("pass")) {
            String pass = request->getParam("pass")->value();
            if (pass.length() > 0 && !pass.startsWith("*")) {
                prefs.putString("pass", pass);
                shouldReboot = true;
            }
        }
        if (request->hasParam("dhcp")) {
            bool dhcp = (request->getParam("dhcp")->value() == "1");
            prefs.putBool("dhcp", dhcp);
            shouldReboot = true;
        }
        if (request->hasParam("ip")) {
            prefs.putString("ip", request->getParam("ip")->value());
            shouldReboot = true;
        }
        if (request->hasParam("gateway")) {
            prefs.putString("gw", request->getParam("gateway")->value());
            shouldReboot = true;
        }
        if (request->hasParam("dns")) {
            prefs.putString("dns", request->getParam("dns")->value());
            shouldReboot = true;
        }

        if (shouldReboot) {
            request->send(200, "text/plain", "WiFi Updated. Rebooting...");
            delay(1000);
            ESP.restart();
        } else {
            request->send(400, "text/plain", "No changes detected");
        }
        ledManager.triggerActivity();
    });
}
