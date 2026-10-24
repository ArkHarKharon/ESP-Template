# Модуль OledManager

## Назначение

**OledManager** — управление OLED-дисплеем SSD1306 128×64 по шине `Wire`
(SDA 17, SCL 18). Отображает служебную информацию: состояние инициализации,
подключение Wi-Fi, режим точки доступа, IP-адрес, аптайм, свободную кучу,
а также прогресс OTA и служебные состояния радиоинтерфейса.

---

## Методы

| Метод | Описание |
|---|---|
| `init()` | Инициализация дисплея, ориентация, шрифт, очистка. |
| `displayOn()` / `displayOff()` | Включение/выключение дисплея. |
| `displayClear()` | Очистка экрана. |
| `displayMcuInit()` | Надпись «MCU Init...». |
| `displayWiFiConnecting()` | Надпись «WiFi Connecting...». |
| `displayWiFiWaiting(x, symbol)` | Надпись «WiFi Waiting» и символ в позиции `x`. |
| `displayJoining()` | Надпись «Joining...». |
| `displaySending()` | Надпись «Sending...». |
| `displayOTAPercent(percent, otaType)` | Прогресс OTA: тип (`FOTA`/`SOTA`) и процент. |
| `displayIpOnPrgButton(ip, host)` | Показ IP и SSID (по нажатию `BOOT`). |
| `displayWiFiAPOnPrgButton(ssid, pass, ip)` | Показ параметров точки доступа. |
| `updateDisplay()` | Основной экран: имя устройства, аптайм, свободная куча, IP или «WiFi: Disconnected». |

---

## Взаимодействие с другими модулями

- **AppConfig** — имя устройства (`device.deviceName`).
- **WiFiManager / WiFi** — состояние подключения и IP-адреса.
- **RTOSManager** — `oledTask` вызывает `updateDisplay()` каждые 50 мс;
  при удержании `BOOT_KEY` показывает IP/SSID или параметры AP.
- **DeepSleepManager** — флаг `goingToSleep` останавливает обновление экрана перед сном.

---

## Зависимости

- `HT_SSD1306Wire.h`
- `HardwarePins.hpp`
- `AppConfig.hpp`
- `OledLogo.hpp` — растровый ресурс 128×64, **не используется** текущей реализацией;
  оставлен как пример для кастомного логотипа.

---

## Особенности

- Синглтон: `OledManager::instance()`.
- Дисплей объявлен как `RTC_DATA_ATTR`, чтобы сохранять состояние между пробуждениями.
- `updateDisplay()` не блокирует задачу: формирует кадр и вызывает `display.display()`.
- Методы `displayJoining`, `displaySending` и `displayOTAPercent` оставлены в интерфейсе
  для проектов, где используются LoRaWAN/OTA; в базовом каркасе они не вызываются.
