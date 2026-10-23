# Changelog

## [1.0.0] — 2026-10-23

### Добавлено
- Чистый каркас проекта для платы Heltec WiFi LoRa 32 V4.
- Инфраструктурные модули: `HardwarePins`, `AppConfig`, `NVSStorage`, `DebugManager`.
- Сетевые модули: `WiFiManager`, `HttpServer`.
- Объектная модель: `ObjectManager`, `Objects` (примеры `RelayObject`, `VarObject`).
- Транспорт: `ITransport`, `HttpTransport`.
- API: `SystemAPI`, `ObjectsAPI`, `TransportAPI`, `TestingAPI`.
- Задачи: `RTOSManager`, `OledManager`, `DeepSleepManager`.
- Сборочные скрипты и патчи.
- Каркас frontend (Vite + Vanilla JS) с демонстрационной вкладкой.
- Примеры `data/config/objects.json` и `data/config/version.json`.

### Удалено
- Бизнес-логика SioTech: `FridgeController`, `FridgeAPI`, `TelegramManager`, `TelegramHandlers`, `PresetsAPI`, специализированные объекты.
- Зависимости: `ThingsBoard`, `MqttClient`, `LoRa`, `LoRaWAN`, `LicenseManager`, `RPCHandler`.
- Секреты и реальные конфигурации.
