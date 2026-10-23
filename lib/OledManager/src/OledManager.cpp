#include "OledManager.hpp"
#include "ObjectManager.hpp"
#include "AppConfig.hpp"

// Singleton realisation
OledManager& OledManager::instance() {
    static OledManager inst;
    return inst;
}

void OledManager::init() {
    display.init();
    display.flipScreenVertically();
    display.setFont(ArialMT_Plain_10);
    display.setTextAlignment(TEXT_ALIGN_LEFT);
    display.clear();
    display.display();
}

void OledManager::displayOn() {
    display.displayOn();
}

void OledManager::displayOff() {
    display.displayOff();
}

void OledManager::displayClear() {
    display.clear();
    display.display();
}

void OledManager::displayMcuInit() {
    display.clear();
    display.drawString(0, 0, "MCU Init...");
    display.display();
}

void OledManager::displayWiFiConnecting() {
    display.clear();
    display.drawString(0, 0, "WiFi Connecting...");
    display.display();
}

void OledManager::displayWiFiWaiting(int x, char symbol) {
    display.clear();
    display.drawString(0, 0, "WiFi Waiting");
    display.drawString(x, 20, String(symbol));
    display.display();
}

void OledManager::displayJoining() {
    display.clear();
    display.drawString(0, 0, "Joining...");
    display.display();
}

void OledManager::displaySending() {
    display.clear();
    display.drawString(0, 0, "Sending...");
    display.display();
}

void OledManager::displayOTAPercent(uint8_t percent, OTA_TYPE otaType) {
    display.clear();
    display.drawString(0, 0, otaType == FOTA ? "FOTA" : "SOTA");
    display.drawString(0, 20, String(percent) + "%");
    display.display();
}

void OledManager::displayIpOnPrgButton(String ip, String host) {
    display.clear();
    display.drawString(0, 0, "IP: " + ip);
    display.drawString(0, 12, "Host: " + host);
    display.display();
}

void OledManager::displayWiFiAPOnPrgButton(String ssidAP, String passwordAP, String ip) {
    display.clear();
    display.drawString(0, 0, "AP: " + ssidAP);
    display.drawString(0, 12, "Pass: " + passwordAP);
    display.drawString(0, 24, "IP: " + ip);
    display.display();
}

#include <WiFi.h>

void OledManager::updateDisplay() {
    display.clear();
    display.setFont(ArialMT_Plain_10);
    display.setTextAlignment(TEXT_ALIGN_LEFT);

    // Базовая системная информация
    display.drawString(0, 0, AppConfig::instance().device.deviceName);

    unsigned long uptime = millis() / 1000;
    display.drawString(0, 12, "Up: " + String(uptime) + "s");
    display.drawString(0, 24, "Heap: " + String(ESP.getFreeHeap()));

    if (WiFi.status() == WL_CONNECTED) {
        display.drawString(0, 36, "IP: " + WiFi.localIP().toString());
    } else {
        display.drawString(0, 36, "WiFi: Disconnected");
    }

    display.display();
}
