# Device Template — Heltec WiFi LoRa 32 V4

Шаблон проекта для быстрой разработки прошивок на базе ESP32 (Heltec WiFi LoRa 32 V4).

## Что внутри

- **Инфраструктура**: `HardwarePins`, `NVSStorage`, `AppConfig`, `DebugManager`.
- **Сеть**: `WiFiManager`, `HttpServer` (ESPAsyncWebServer).
- **Объектная модель**: `ObjectManager`, `Objects` (`AbstractDeviceObject`, `ObjectRegistry`, `RelayObject`, `VarObject`), `DevicePayload`.
- **Транспорт**: `ITransport`, `HttpTransport`.
- **Задачи**: `RTOSManager` (FreeRTOS), `OledManager`, `DeepSleepManager`.
- **API**: `SystemAPI`, `ObjectsAPI`, `TransportAPI`, `TestingAPI`.
- **Сборка**: `platformio.ini`, `boards/`, `variants/`, `scripts/` (патчи, gzip, копирование бинарников).
- **Frontend**: каркас на Vite (Vanilla JS) с демонстрационной вкладкой.
- **Данные**: `data/config/objects.json` (пример: реле + датчик), `data/config/version.json`.

## Требования

- PlatformIO Core (рекомендуется 6.x).
- Node.js 18+ и npm (для сборки frontend).
- Плата Heltec WiFi LoRa 32 V4, 16 MB flash, LittleFS.

## Быстрый старт

1. Скопируйте шаблон в новую папку.
2. Переименуйте проект (см. чеклист ниже).
3. Соберите прошивку:
   ```bash
   pio run
   ```
4. Прошейте плату:
   ```bash
   pio run --target upload
   ```
5. Соберите и загрузите файловую систему:
   ```bash
   pio run --target buildfs
   pio run --target uploadfs
   ```
6. Соберите frontend:
   ```bash
   cd frontend
   npm install
   npm run build
   ```
   Ассеты попадут в `data/`.

## Чеклист нового проекта

- [ ] Изменить `deviceName` в `data/config/device.json` (или через веб-интерфейс).
- [ ] Настроить `data/config/wifi.json` (SSID/пароль).
- [ ] Настроить `data/config/integrations.json` (URL/токен сервера).
- [ ] Проверить пины в `lib/HardwarePins/include/HardwarePins.hpp`.
- [ ] Обновить `data/config/objects.json` под свои объекты.
- [ ] Собрать и прошить.
- [ ] Проверить старт AP + веб-интерфейс.

## Структура

```text
DP_Template/
├── .gitignore
├── README.md
├── CHANGELOG.md
├── platformio.ini
├── boards/
├── variants/
├── include/
├── src/
├── lib/
├── scripts/
├── data/
│   └── config/
└── frontend/
```

## Патчи и сборка

Скрипты `scripts/apply_all_patches.py`, `scripts/gzip_data.py`, `scripts/copy_bins.py` запускаются автоматически через `extra_scripts`. Патчи для сторонних библиотек находятся в `include/` и `scripts/patches/`.

## Лицензия

Внутренний шаблон. Используйте по назначению.
