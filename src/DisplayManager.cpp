#include "DisplayManager.h"
#include "fonts/jetbrains_bold_10.cpp"

DisplayManager *DisplayManager::instance = nullptr;

DisplayManager::DisplayManager(I2cBusCoordinator &coordinator)
    : oled(U8G2_R0, U8X8_PIN_NONE), coordinator_(coordinator) {
    instance = this;
}

void DisplayManager::begin() {
    if (ready) return;
    const unsigned long now = millis();

    if (now - lastPresenceCheck < PRESENCE_CHECK_INTERVAL) {
        return;
    }
    lastPresenceCheck = now;

    const bool present = isDisplayPresent();
    if (!present) {
        lastPresenceState = false;
        return;
    }

    if (!lastPresenceState) {
        coordinator_.executeDisplayOperation([&]() {
            Wire.end();
            Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN, OLED_I2C_FREQ);
        });
        delay(10);
    }
    lastPresenceState = true;

    coordinator_.executeDisplayOperation([&]() {
        oled.setI2CAddress(static_cast<uint8_t>(OLED_I2C_ADDRESS << 1));
        ready = oled.begin();
    });

    oled.enableUTF8Print();
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x12_tr);
    oled.drawStr(30, 32, "BOOTING...");
    oled.sendBuffer();
}

bool DisplayManager::isDisplayPresent() const {
    bool present = false;
    coordinator_.executeDisplayOperation([&present]() {
        Wire.beginTransmission(static_cast<uint8_t>(OLED_I2C_ADDRESS));
        present = Wire.endTransmission() == 0;
    });
    return present;
}

void DisplayManager::update(const SensorData &data, bool lightState) {
    const unsigned long now = millis();
    if (ready && now - lastPresenceCheck >= PRESENCE_CHECK_INTERVAL) {
        lastPresenceCheck = now;
        if (!isDisplayPresent()) {
            ready = false;
            lastPresenceState = false;
            return;
        }
    }

    if (!ready) {
        begin();
    }
    coordinator_.executeDisplayOperation([this, &data, &lightState]() {
        render(data.temperature, data.humidity, data.pressure, lightState);
    });
}

void DisplayManager::addLog(const String &msg) {
    String trimmedMsg = msg;
    if (trimmedMsg.length() > 26) {
        trimmedMsg = trimmedMsg.substring(0, 26) + "...";
    }

    for (int i = 0; i < 5; ++i) {
        logs[i] = logs[i + 1];
    }
    logs[5] = trimmedMsg;
}

void DisplayManager::logSink(const String &msg) {
    if (instance) instance->addLog(msg);
}

void DisplayManager::render(float temp, float humi, float pres, bool light) {
    if (!ready) return;

    oled.clearBuffer();

    oled.setDrawColor(1);
    oled.drawBox(0, 0, 128, 15);

    oled.setDrawColor(0);
    oled.setFont(jetbrains_bold_10);
    oled.setCursor(2, 12);
    oled.printf("%4.1fC %2.0f%% %4.0fhPa", temp, humi, pres);

    oled.setDrawColor(1);

    oled.drawBox(0, 16, 128, 12);

    oled.setDrawColor(0);
    oled.setCursor(2, 25);
    oled.printf("LIGHT: %s", light ? "[X]" : "[ ]");

    oled.setDrawColor(1);

    oled.setFont(u8g2_font_3x5im_tr);
    for (int i = 0; i < 6; ++i) {
        if (!logs[i].isEmpty()) {
            oled.setCursor(0, 33 + (i * 6));
            oled.print(">" + logs[i]);
        }
    }

    oled.sendBuffer();
}
