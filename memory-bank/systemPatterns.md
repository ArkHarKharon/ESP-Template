# System Patterns

## 1. Общая архитектура

```text
Frontend (Vite + Vanilla JS)
        │ HTTP /api/...
        ▼
ESP32 Firmware (Arduino + FreeRTOS)
  setup() → HardwarePins → OLED → LittleFS → AppConfig → ObjectRegistry
          → ObjectManager → WiFiManager → HttpServer → RTOS tasks
  core 0: httpTelemetryTask, netCheckTask
  core 1: objectReadTask, oledTask
  ObjectManager → DevicePayload (gSharedPayload + mutex) → HttpTransport → HTTP servers
```

## 2. Порядок инициализации

1. `delay(500)`, `Serial.begin(115200)`.
2. Настройка `BOOT_KEY` и `LED_BUILTIN`.
3. Создание `gPayloadMutex` и `gWifiSendTrigger`.
4. `Wire1.begin(WIRE1_SDA, WIRE1_SCL)`.
5. `OledManager::init()`, `displayMcuInit()`.
6. `LittleFS.begin(true)`.
7. `AppConfig::loadAll()` — секции из NVS.
8. `registerObjectTypes()` — `relay`, `var_float`, `var_bool`.
9. `ObjectManager::loadFromLittleFS()`, `initAll()`.
10. `WiFiManager::begin()` — STA или AP; запускает `HttpServer`.
11. `HttpServer::begin()` — повторный вызов защищён `_started`.
12. Создание четырёх задач через `rtosManager.addTask()`.
13. Вывод `Setup OK` и свободной кучи.

`loop()` пуст.

## 3. Объектная модель

- `AbstractDeviceObject` — базовый интерфейс: `begin`, `read`, `readValues`, `writeFloat`, `writeBool`,
  метаданные (`id`, `name`, `variable`, `enabled`, `typeName`, `unit`), `toJSON`.
- `ObjectRegistry` — фабрика по строковому `type`; регистрация в `main.cpp`.
- `RelayObject` — GPIO-реле (`pin`, `active_level`, `initial_state`).
- `VarFloatObject` / `VarBoolObject` — глобальные переменные (`initial`, `unit`, `description`).
- `ObjectManager` — владеет вектором `unique_ptr`, кэшем значений, моками и мьютексом.

## 4. Поток телеметрии

1. `objectReadTask` обновляет кэш `ObjectManager`.
2. Снимок копируется в `gSharedPayload` под `gPayloadMutex`.
3. `httpTelemetryTask` или `TransportAPI` передаёт снимок в `HttpTransport`.
4. `HttpTransport` отправляет POST на каждый сервер из `integrations.servers`
   по пути `/api/v1/<token>/telemetry`.

## 5. HTTP-слой

- `HttpServer` — единственный `AsyncWebServer` на порту 80.
- Регистрация: `SystemAPI`, `NoCodeAPI`, `TransportAPI`, `TestingAPI`.
- Статика из LittleFS, gzip при наличии `.gz`.
- SPA fallback на `index.html`; неизвестные `/api/*` → JSON 404.

## 6. Хранение

- **NVS** (пространство `config`): секции `device`, `wifi`, `timeouts`, `integrations`, `hardware`.
- **LittleFS**: `/config/objects.json`, `/config/version.json`, `/config/overridedPayload.json`,
  веб-ассеты.
- `AppConfig` по умолчанию сохраняет секции в NVS; файловый режим поддерживается утилитами,
  но не используется текущими `load()`/`save()`.

## 7. Синхронизация и память

- `gPayloadMutex` защищает `gSharedPayload`; создаётся в `main.cpp`.
- `ObjectManager::_mutex` защищает кэш и вектор объектов.
- `gWifiSendTrigger` — бинарный семафор внеочередной отправки.
- `goingToSleep` — флаг остановки задач перед сном.
- Watchdog `objectReadTask`: перезагрузка при свободной куче < 20 000 байт.
- `updatePayload()`/`update()` переиспользуют строки для снижения фрагментации.

## 8. Точки расширения

| Что | Куда |
|---|---|
| Новый тип объекта | Наследник `AbstractDeviceObject` + `registerType()` |
| Новый API | Namespace `registerRoutes()` + вызов в `HttpServer::begin()` |
| Новый транспорт | Реализация `ITransport` + задача отправки |
| Новая секция конфига | Структура + обработка в `SystemAPI` |
| Новая вкладка | `frontend/src/` + `npm run build` |
