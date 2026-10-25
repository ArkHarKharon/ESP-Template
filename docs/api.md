# HTTP API

## 1. Общие сведения

- Базовый URL: `http://<device-ip>/` (в режиме AP — `http://192.168.4.1/`).
- Формат обмена: JSON (`Content-Type: application/json`).
- API регистрируется в `HttpServer::begin()` модулями `SystemAPI`, `NoCodeAPI`, `TransportAPI`, `TestingAPI`.
- Неизвестный маршрут `/api/*` возвращает `404 {"status":"error","msg":"api route not found"}`.

---

## 2. SystemAPI

| Метод | Маршрут | Назначение |
|---|---|---|
| GET | `/api/system/status` | Состояние устройства |
| GET | `/api/system/files` | Список файлов в корне LittleFS |
| POST | `/api/system/restart` | Перезагрузка |
| GET | `/api/config?section=<section>` | Чтение секции конфигурации |
| POST | `/api/config?section=<section>` | Сохранение секции конфигурации |

### GET /api/system/status

Пример ответа:

```json
{
  "uptime": 123,
  "freeHeap": 210000,
  "heapMin": 190000,
  "maxAllocHeap": 110000,
  "taskCount": 12,
  "chipRev": 2,
  "flashSize": 16777216,
  "cpuFreqMHz": 240,
  "deviceName": "GenericDevice",
  "wifi": {
    "connected": false,
    "ssid": "",
    "ip": "0.0.0.0",
    "rssi": 0,
    "apMode": true,
    "apIp": "192.168.4.1"
  }
}
```

### GET /api/system/files

Возвращает массив файлов в корне LittleFS:

```json
[{"name":"/index.html","size":1234},{"name":"/bundle.js","size":5678}]
```

### POST /api/system/restart

Ответ: `200 {"status":"ok","msg":"restarting"}`. Перезагрузка выполняется через 1 с.

### GET /api/config?section=<section>

Допустимые секции: `wifi`, `device`, `timeouts`, `integrations`, `hardware`.
Возвращает JSON секции. При неизвестной секции — `{"status":"error","msg":"unknown section"}`.

### POST /api/config?section=<section>

Тело — JSON с полями секции. Ответ: `200 {"status":"ok"}` или
`400 {"status":"error","msg":"parse or save failed"}`.

| Секция | Принимаемые поля |
|---|---|
| `wifi` | `ssid`, `password`, `apPassword` (поле `apSsid` не применяется) |
| `device` | `deviceName`, `sendPayloadMode` (поле `isOverridePayloadMode` не применяется) |
| `timeouts` | `objectsReadTimeoutMs`, `wiFiTxIntervalMs` |
| `integrations` | `servers[]` c полями `url`, `token` |
| `hardware` | объект `rs485` с полями `tx`, `rx`, `de`, `re`, `uart`, `baud`, `auto_tx` |

---

## 3. NoCodeAPI (ObjectsAPI)

| Метод | Маршрут | Назначение |
|---|---|---|
| GET | `/api/nocode/objects` | Все объекты с конфигурацией |
| POST | `/api/nocode/objects/add` | Добавить объект (JSON) |
| POST | `/api/nocode/objects/delete` | Удалить объект по `id` |
| POST | `/api/nocode/objects/replace` | Полностью заменить набор объектов |
| GET | `/api/nocode/variables` | Снимок значений переменных |
| POST | `/api/nocode/variables/set` | Установить значение переменной |
| GET | `/api/nocode/object-types` | Зарегистрированные типы |

### GET /api/nocode/objects
### POST /api/nocode/objects/add

Тело — один объект в формате `objects.json`:

```json
{
  "id": "temp2",
  "name": "Second Sensor",
  "type": "var_float",
  "variable": "temperature2",
  "enabled": true,
  "config": { "initial": 0.0, "unit": "C", "description": "Second float variable" }
}
```

Ответ: `200 {"status":"ok","msg":"Object added"}`. Если `id`/`variable` уже существуют,
тип не зарегистрирован или конфигурация некорректна — `409` с описанием ошибки.
Добавленный объект сохраняется в `/config/objects.json`.

### POST /api/nocode/objects/delete

Тело — идентификатор объекта:

```json
{ "id": "relay1" }
```

Ответ: `200 {"status":"ok"}` или `404 {"status":"error","msg":"not found"}`.

### POST /api/nocode/objects/replace

Тело — массив объектов:

```json
[
  {
    "id": "relay1",
    "name": "Test Relay",
    "type": "relay",
    "variable": "relay1",
    "enabled": true,
    "config": { "pin": 25, "active_level": "LOW", "initial_state": false }
  }
]
```

Ответ: `200 {"status":"ok","msg":"Objects replaced"}` или `400` при ошибке JSON/создания.

### GET /api/nocode/variables

По умолчанию возвращаются только включённые объекты (`enabled: true`).
С параметром `?all=1` возвращаются все объекты, включая выключенные — это
использует вкладка «Переменные» для управления. Каждый элемент содержит поле
`enabled`.

Пример ответа:

```json
[
  {
    "id": "relay1",
    "variable": "relay1",
    "name": "Test Relay",
    "type": "relay",
    "enabled": true,
    "isMocked": false,
    "valueType": "bool",
    "value": false
  },
  {
    "id": "temp1",
    "variable": "temperature",
    "name": "Test Sensor",
    "type": "var_float",
    "enabled": true,
    "isMocked": false,
    "valueType": "float",
    "value": "25.00",
    "valid": true,
    "unit": "C",
    "global": true
  }
]
```

### POST /api/nocode/variables/set

```json
{ "variable": "relay1", "value": true }
```

- Для `bool` вызывается `setGlobalBool`.
- Для числа вызывается `setGlobalFloat`.
- Ответ: `200 {"status":"ok"}` или `404 {"status":"error","msg":"variable not found"}`.

### GET /api/nocode/object-types

```json
["relay", "var_float", "var_bool"]
```

---

## 4. TestingAPI

| Метод | Маршрут | Назначение |
|---|---|---|
| POST | `/api/testing/mock` | Установить подмену значения |
| POST | `/api/testing/mock/clear` | Снять подмену |
| GET | `/api/testing/overrided-payload/mode` | Текущий режим подмены payload |
| POST | `/api/testing/overrided-payload/mode` | Включить/выключить режим |
| GET | `/api/testing/overrided-payload` | Прочитать файл подмены |
| POST | `/api/testing/overrided-payload` | Записать файл подмены |

### POST /api/testing/mock

```json
{ "key": "temperature", "value": "42.5" }
```

`key` — имя переменной. Ответ: `200 {"status":"ok"}`.

### POST /api/testing/mock/clear

```json
{ "key": "temperature" }
```

Ответ: `200 {"status":"ok"}`.

### GET /api/testing/overrided-payload/mode

```json
{ "mode": false }
```

### POST /api/testing/overrided-payload/mode

```json
{ "mode": true }
```

Сохраняет флаг `device.isOverridePayloadMode` в NVS.

### GET /api/testing/overrided-payload

Возвращает содержимое `/config/overridedPayload.json` или
`404 {"status":"error","msg":"file not found"}`.

### POST /api/testing/overrided-payload

Тело — валидный JSON (объект или массив). Сохраняется в `/config/overridedPayload.json`.
Ответ: `200 {"status":"ok"}`.

---

## 5. TransportAPI

### POST /api/transport/send

Отправляет текущий `gSharedPayload` через доступный транспорт.

```json
{ "transport": "http" }
```

- Поле `transport` в текущей реализации не анализируется: выбор определяется
  `device.sendPayloadMode`.
- Ответ: `200 {"status":"ok"}` или `503 {"status":"error","msg":"transport unavailable or failed"}`.

---

## 6. Формат ошибок

```json
{ "status": "error", "msg": "краткое описание" }
```

Коды: `400` — неверный запрос/JSON, `404` — не найдено, `500` — внутренняя ошибка,
`503` — транспорт недоступен.

---

## 7. Ограничения текущей реализации

- Нет `POST /api/nocode/objects` для добавления одного объекта: используйте
  `replace` (полная замена) или `delete` + `replace`.
- Маршруты `tasks`, `program`, `state`, `preset`, `presets`, упомянутые в комментариях
  заголовка `ObjectsAPI.hpp`, не реализованы.
- `POST /api/config?section=objects` не поддерживается: объекты управляются через NoCode API.
- `POST /api/config?section=wifi` не сохраняет `apSsid`.
- `POST /api/config?section=device` не сохраняет `isOverridePayloadMode`
  (используйте `/api/testing/overrided-payload/mode`).
