#pragma once
#include "HT_SSD1306Wire.h"
#include "HardwarePins.hpp"

extern RTC_DATA_ATTR SSD1306Wire display;

enum OTA_TYPE {
    FOTA,
    SOTA
};

class OledManager {
public:
    // Singleton
    static OledManager& instance();

    void init();
    void displayOn();
    void displayOff();
    void displayClear();
    void displayMcuInit();
    void displayWiFiConnecting();
    void displayWiFiWaiting(int x, char symbol);
    void displayJoining();
    void displaySending();
    void displayOTAPercent(uint8_t percent, OTA_TYPE otaType);
    void displayIpOnPrgButton(String ip, String host);
    void displayWiFiAPOnPrgButton(String ssidAP, String passwordAP, String ip);

    // v3: отображение переменных из ObjectManager
    // Вызывать из oledTask вместо displaySensorInfo
    void updateDisplay();
};
