#include "OledManager.hpp"
#include "ObjectManager.hpp"
#include "AppConfig.hpp"
#include <WiFi.h>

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

// ================================================================== //
//  Кэш страниц: перестраивается только при изменении состава объектов  //
// ================================================================== //
void OledManager::rebuildPages() {
    const uint32_t version = ObjectManager::instance().structureVersion();

    if (_pagesReady && version == _pagesVersion) return;

    // getVariablesSnapshot() копирует метаданные под мьютексом и НЕ читает
    // значения → безопасно вызывать из oledTask, не блокируя надолго.
    const std::vector<ObjectVariableMeta> vars =
        ObjectManager::instance().getVariablesSnapshot(false);

    // Снимок не удался (мьютекс занят) → не затираем текущий кэш и пробуем
    // снова на следующем кадре. Пустой список при countEnabled()==0 — легитимен.
    if (vars.empty() && ObjectManager::instance().countEnabled() > 0) return;

    _pages.clear();
    _pages.reserve(vars.size());
    for (const auto& v : vars) {
        if (v.variable.isEmpty()) continue;
        OledPageItem item;
        item.variable = v.variable;
        item.name     = v.name;
        item.unit     = v.unit;
        item.type     = v.type;
        item.isBool   = v.isBool;
        _pages.push_back(item);
    }

    _pagesVersion = version;
    _pagesReady   = true;

    // После перестройки индекс страницы мог выйти за новые границы.
    if (_currentPage >= pageCount()) _currentPage = 0;

    Serial.printf("[OledManager] Страниц переменных: %u (version=%u)\n",
                  (unsigned)_pages.size(), (unsigned)_pagesVersion);
}

// ================================================================== //
//  Нижняя строка: единица измерения слева + индикатор страницы справа  //
// ================================================================== //
void OledManager::drawFooter(const String& left, size_t pageNumber) {
    display.setFont(ArialMT_Plain_10);

    display.setTextAlignment(TEXT_ALIGN_LEFT);
    if (!left.isEmpty()) display.drawString(0, 50, left);

    display.setTextAlignment(TEXT_ALIGN_RIGHT);
    display.drawString(display.width(), 50,
                       String(pageNumber) + "/" + String(pageCount()));

    display.setTextAlignment(TEXT_ALIGN_LEFT);
}

// ================================================================== //
//  Страница 1: системный статус                                       //
// ================================================================== //
void OledManager::renderSystemPage() {
    display.setFont(ArialMT_Plain_10);
    display.setTextAlignment(TEXT_ALIGN_LEFT);

    display.drawString(0, 0, AppConfig::instance().device.deviceName);

    unsigned long uptime = millis() / 1000;
    display.drawString(0, 12, "Up: " + String(uptime) + "s");
    display.drawString(0, 24, "Heap: " + String(ESP.getFreeHeap()));

    if (WiFi.status() == WL_CONNECTED) {
        display.drawString(0, 36, "IP: " + WiFi.localIP().toString());
    } else {
        display.drawString(0, 36, "WiFi: Disconnected");
    }

    drawFooter("SYSTEM", _currentPage + 1);
}

// ================================================================== //
//  Страница переменной: одно значение на страницу                     //
//  Значение читается ВЖИВУЮ каждый кадр (50 мс), метаданные — из кэша. //
// ================================================================== //
// ArialMT_Plain_10 не содержит кириллических глифов, поэтому имена вида
// «Температура» на экране не видны. Транслитерируем в латиницу для OLED.
static String transliterateToLatin(const String& src) {
    String out;
    out.reserve(src.length());
    const uint8_t* p = (const uint8_t*)src.c_str();
    while (*p) {
        const uint8_t c = *p;
        if (c < 0x80) { out += (char)c; ++p; continue; }

        // Кириллица в UTF-8: два байта 0xD0/0xD1 + 0x80..0xBF
        if ((c == 0xD0 || c == 0xD1) && p[1]) {
            const uint16_t code = ((c & 0x1F) << 6) | (p[1] & 0x3F);
            char latin = '?';
            switch (code) {
                // Заглавные
                case 0x410: latin='A'; break;  // А
                case 0x411: latin='B'; break;  // Б
                case 0x412: latin='V'; break;  // В
                case 0x413: latin='G'; break;  // Г
                case 0x414: latin='D'; break;  // Д
                case 0x415: latin='E'; break;  // Е
                case 0x416: latin='Z'; break;  // Ж
                case 0x417: latin='Z'; break;  // З
                case 0x418: latin='I'; break;  // И
                case 0x419: latin='Y'; break;  // Й
                case 0x41A: latin='K'; break;  // К
                case 0x41B: latin='L'; break;  // Л
                case 0x41C: latin='M'; break;  // М
                case 0x41D: latin='N'; break;  // Н
                case 0x41E: latin='O'; break;  // О
                case 0x41F: latin='P'; break;  // П
                case 0x420: latin='R'; break;  // Р
                case 0x421: latin='S'; break;  // С
                case 0x422: latin='T'; break;  // Т
                case 0x423: latin='U'; break;  // У
                case 0x424: latin='F'; break;  // Ф
                case 0x425: latin='K'; break;  // Х
                case 0x426: latin='C'; break;  // Ц
                case 0x427: latin='C'; break;  // Ч
                case 0x428: latin='S'; break;  // Ш
                case 0x429: latin='S'; break;  // Щ
                case 0x42A: latin=' '; break;  // Ъ
                case 0x42B: latin='Y'; break;  // Ы
                case 0x42C: latin=' '; break;  // Ь
                case 0x42D: latin='E'; break;  // Э
                case 0x42E: latin='Y'; break;  // Ю
                case 0x42F: latin='Y'; break;  // Я
                // Строчные
                case 0x430: latin='a'; break;
                case 0x431: latin='b'; break;
                case 0x432: latin='v'; break;
                case 0x433: latin='g'; break;
                case 0x434: latin='d'; break;
                case 0x435: latin='e'; break;
                case 0x436: latin='z'; break;
                case 0x437: latin='z'; break;
                case 0x438: latin='i'; break;
                case 0x439: latin='y'; break;
                case 0x43A: latin='k'; break;
                case 0x43B: latin='l'; break;
                case 0x43C: latin='m'; break;
                case 0x43D: latin='n'; break;
                case 0x43E: latin='o'; break;
                case 0x43F: latin='p'; break;
                case 0x440: latin='r'; break;
                case 0x441: latin='s'; break;
                case 0x442: latin='t'; break;
                case 0x443: latin='u'; break;
                case 0x444: latin='f'; break;
                case 0x445: latin='k'; break;
                case 0x446: latin='c'; break;
                case 0x447: latin='c'; break;
                case 0x448: latin='s'; break;
                case 0x449: latin='s'; break;
                case 0x44A: latin=' '; break;
                case 0x44B: latin='y'; break;
                case 0x44C: latin=' '; break;
                case 0x44D: latin='e'; break;
                case 0x44E: latin='y'; break;
                case 0x44F: latin='y'; break;
                default:    latin='?'; break;
            }
            out += latin;
            p += 2;
            continue;
        }
        ++p; // неизвестный многобайтовый символ — пропускаем
    }
    return out;
}

void OledManager::renderVariablePage(const OledPageItem& item) {
    display.setFont(ArialMT_Plain_10);
    display.setTextAlignment(TEXT_ALIGN_LEFT);

    // 1. Имя переменной (транслитерируем, т.к. ArialMT не поддерживает кириллицу)
    String title = item.name.isEmpty() ? item.variable : transliterateToLatin(item.name);
    display.drawStringMaxWidth(0, 0, display.width(), title);

    // 2. Значение — крупным шрифтом (ArialMT_Plain_24 высотой 28 px)
    display.setFont(ArialMT_Plain_24);

    String valueText;
    if (item.isBool) {
        valueText = ObjectManager::instance().getBool(item.variable, false)
                        ? "ON" : "OFF";
    } else {
        const float val = ObjectManager::instance().getFloat(item.variable, NAN);
        valueText = isnan(val) ? String("--") : String(val, 2);
    }

    // y=20: 20+28=48, футер начинается с 50 — ничего не перекрывается
    display.drawStringMaxWidth(0, 20, display.width(), valueText);

    // 3. Нижняя строка: unit + индикатор страницы
    drawFooter(item.unit, _currentPage + 1);
}

// ================================================================== //
//  updateDisplay — вызывается oledTask каждые 50 мс                   //
//                                                                    //
//  Ротация: System → Variable 1 → Variable 2 → ... каждые 5000 мс.   //
//  Значения обновляются каждый кадр, страница меняется по таймеру.    //
// ================================================================== //
void OledManager::updateDisplay() {
    // 1. Актуализируем кэш метаданных при изменении состава объектов
    rebuildPages();

    // 2. Таймер ротации
    const unsigned long now = millis();
    if (!_rotationTimerStarted) {
        _lastPageChangeMs    = now;
        _rotationTimerStarted = true;
    } else if (now - _lastPageChangeMs >= PAGE_ROTATE_MS) {
        _lastPageChangeMs = now;
        _currentPage = (_currentPage + 1) % pageCount();
    }

    // 3. Отрисовка текущей страницы
    display.clear();
    display.setFont(ArialMT_Plain_10);
    display.setTextAlignment(TEXT_ALIGN_LEFT);

    if (_currentPage == 0 || _pages.empty()) {
        renderSystemPage();
    } else {
        const size_t idx = _currentPage - 1;
        if (idx < _pages.size()) {
            renderVariablePage(_pages[idx]);
        } else {
            _currentPage = 0;
            renderSystemPage();
        }
    }

    display.display();
}
