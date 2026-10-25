# Конвейер данных (Data Pipeline)

Документ описывает путь данных в шаблоне: от состояния объектов (`relay`, `var_float`,
`var_bool`) до JSON-снимка, который отправляется на внешний сервер. Здесь же — точки
вмешательства (моки, подмена payload), правила потокобезопасности и известные ограничения.

---

## 1. Назначение и границы

Конвейер отвечает за три задачи:

1. **Сбор состояния** — получить актуальные значения всех включённых объектов.
2. **Формирование снимка** — упаковать значения в `DevicePayload` («ключ → строка»).
3. **Доставка** — отправить JSON по HTTP на серверы из `AppConfig::integrations.servers`.

Конвейер **не** отвечает за:

- хранение конфигурации и состава объектов (это `AppConfig` и `ObjectManager::saveToLittleFS()`);
- приём команд от сервера (шаблон работает по модели «устройство → сервер»);
- бизнес-логику датчиков (её реализует конкретный класс объекта).

---

## 2. Участники

| Компонент | Роль в конвейере | Где находится |
|---|---|---|
| `ObjectManager` | Владелец объектов и кэша значений, применяет моки, собирает снимок | `lib/ObjectManager` |
| `AbstractDeviceObject` и наследники | Источник значений (`readValues`), приёмник команд (`writeFloat`/`writeBool`) | `lib/Objects` |
| `DevicePayload` | Контейнер «ключ → строковое значение», сериализация в JSON | `lib/DevicePayload` |
| `gSharedPayload` | Глобальный снимок, общий для задач | `lib/DevicePayload/src/DevicePayload.cpp` |
| `gPayloadMutex` | Мьютекс доступа к `gSharedPayload` | создаётся в `src/main.cpp` |
| `gWifiSendTrigger` | Бинарный семафор внеочередной отправки | создаётся в `src/main.cpp` |
| `RTOSManager::objectReadTask` | Обновляет `gSharedPayload` с заданным интервалом | `lib/RTOSManager` |
| `RTOSManager::httpTelemetryTask` | Читает снимок и вызывает транспорт | `lib/RTOSManager` |
| `HttpTransport` | Формирует и отправляет POST-запрос | `lib/Transports` |
| `TransportAPI` | Ручная отправка текущего снимка по запросу | `lib/API` |

---

## 3. Схема потока

```text
   Объекты (RelayObject, VarFloatObject, VarBoolObject)
        │  readValues()  +  моки из _mocks (ObjectManager)
        ▼
   ObjectManager: _floatValues / _boolValues / _validFlags   (под _mutex)
        │  toPayload()  — полный снимок при изменении числа объектов
        │  updatePayload() — горячее обновление на месте
        ▼
   DevicePayload (локальный snap в objectReadTask)
        │  копирование под gPayloadMutex (таймаут 20 мс)
        ▼
   gSharedPayload ──────────────────────────────────────────────┐
        │                                                        │
        │  httpTelemetryTask (core 0)                            │  TransportAPI
        │  ждёт gWifiSendTrigger / интервал wiFiTxIntervalMs      │  POST /api/transport/send
        ▼                                                        ▼
   HttpTransport::send(snapshot)
        │  toJSONString()
        ▼
   POST http(s)://<host>:<port>/api/v1/<token>/telemetry
```

---

## 4. Этапы конвейера

### 4.1. Формирование состояния

- Каждый включённый объект отдаёт значения через `readValues(...)`.
- `ObjectManager::flushValuesToCache()` обходит объекты и пишет значения в
  `_floatValues`, `_boolValues`, `_validFlags` под собственным мьютексом `_mutex`.
  Запись идёт напрямую в `std::map`, поэтому после первого цикла аллокаций нет.
- Вызывается при `initAll()`, после CRUD-операций и из `readAll()`.
- `readAll()` в текущей прошивке **не вызывается из задач**: кэш обновляется при
  инициализации и при операциях записи. Опрос датчиков по таймеру пока не подключён.

### 4.2. Моки и приоритет значений

- `ObjectManager::setMock(variable, value)` кладёт строку в `_mocks`, `clearMock()` —
  удаляет ключ (полная очистка, а не запись пустой строки).
- В `updatePayload()` мок имеет приоритет над реальным значением:
  - `float`: берётся `_mocks[var].toFloat()`; если мок выглядит как `true/false/on/off`
    или пуст, значение приводится к `0` и попадает в float-часть как число;
  - `bool`: `true`, если строка равна `true` или `1`; `on` в payload даёт `false`
    (в отличие от `getBool()`, который понимает `on`).
- `toPayload()` (полный снимок при изменении числа объектов) моки **не учитывает**:
  он читает только `_floatValues`/`_boolValues`. На следующем цикле с неизменным
  составом `updatePayload()` снова применяет моки.
- `isValid(var)` возвращает `true` для любой замоканной переменной, независимо от `NaN`.
- Моки живут только в RAM: в `objects.json` не сохраняются и теряются при перезагрузке.

### 4.3. Сборка снимка (`toPayload` / `updatePayload`)

| Метод | Когда используется | Поведение |
|---|---|---|
| `toPayload(payload)` | Число включённых объектов изменилось | `payload.add(...)` для всех float (кроме `NaN`) и bool |
| `updatePayload(payload)` | Состав объектов не менялся | `payload.update(...)` на месте, без переаллокации ключей |

- Выбор режима делает `objectReadTask`: сравнивает `countEnabled()` с предыдущим
  значением (`lastObjectCount`).
- `DevicePayload::add()` заменяет значение при совпадении ключа; `update()`
  переиспользует существующий `String`-буфер и предназначен для горячего пути.

### 4.4. Публикация общего снимка

- `objectReadTask` (core 1, приоритет 2, стек 4096) копирует локальный снимок в
  `gSharedPayload` под `gPayloadMutex` (таймаут 20 мс).
- Если мьютекс не взят за 20 мс, итерация пропускается — данные не теряются,
  следующий цикл повторит попытку.
- Пауза между итерациями — `AppConfig::timeouts.objectsReadTimeoutMs`
  (по умолчанию 15 000 мс).
- Watchdog: при свободной куче < 20 000 байт задача перезагружает устройство.

### 4.5. Передача

Автоматическая отправка — `httpTelemetryTask` (core 0, приоритет 2):

1. Ждёт `gWifiSendTrigger` с таймаутом `AppConfig::timeouts.wiFiTxIntervalMs`
   (по умолчанию 30 000 мс) либо просто выдерживает интервал, если семафор не создан.
2. Копирует `gSharedPayload` под `gPayloadMutex` (таймаут 100 мс).
3. Пропускает отправку, если снимок пуст.
4. Вызывает `HttpTransport::instance().send(snapshot)`.

Ручная отправка — `POST /api/transport/send` (`TransportAPI`):

1. Читает `gSharedPayload` под мьютексом (таймаут 100 мс).
2. Проверяет `device.sendPayloadMode`; сейчас поддерживается только `HTTP`.
3. Возвращает `200` при успехе и `503` при недоступном транспорте или ошибке.

### 4.6. Сериализация и HTTP

- `DevicePayload::toJSONString()` собирает объект `{"key":value,...}`:
  числа и `true`/`false` — без кавычек, остальные строки — в кавычках.
- `HttpTransport` проверяет доступность (Wi-Fi подключён и список серверов не пуст),
  разбирает URL, формирует POST на `/api/v1/<token>/telemetry`, поддерживает HTTP и
  HTTPS (`WiFiClientSecure`, `setInsecure()`).
- Таймаут подключения 10 с, ожидание ответа 5 с; успех — коды 200/201.
- Успех хотя бы на одном сервере делает результат `send()` истинным.

---

## 5. Подмена payload для отладки

- `/config/overridedPayload.json` хранит JSON-объект или массив; путь доступен через
  `DevicePayload::getOverridedPayloadPath()`.
- `DevicePayload::getOverridedPayload()` читает файл и превращает его в набор
  «ключ → значение».
- Включается флагом `device.isOverridePayloadMode` через Testing API:
  `GET/POST /api/testing/overrided-payload/mode`.
- Файл читается и записывается через `GET/POST /api/testing/overrided-payload`.

> **Фактическое состояние:** в текущей прошивке `getOverridedPayload()` не вызывается
> из `objectReadTask` или `httpTelemetryTask`, поэтому режим подмены **не влияет** на
> автоматическую отправку. Это заготовка: чтобы включить подмену в конвейер, нужно
> в `objectReadTask` при `isOverridePayloadMode == true` подставлять
> `DevicePayload::getOverridedPayload()` вместо `toPayload()`/`updatePayload()`.

---

## 6. Периодичность и триггеры

| Событие | Что происходит |
|---|---|
| Истечение `objectsReadTimeoutMs` | `objectReadTask` обновляет кэш и публикует снимок |
| Истечение `wiFiTxIntervalMs` | `httpTelemetryTask` отправляет снимок |
| `POST /api/transport/send` | Немедленная отправка текущего `gSharedPayload` |
| `gWifiSendTrigger` | Должен прерывать ожидание интервала; **сейчас никто не вызывает `xSemaphoreGive`** |

> **Ограничение:** внеочередной триггер объявлен и создаётся в `main.cpp`, но ни один
> обработчик API или объект его не выставляет. Отправка фактически идёт только по
> интервалу. Чтобы включить немедленную отправку после изменения значения, вызовите
> `xSemaphoreGive(gWifiSendTrigger)` в соответствующем обработчике.

---

## 7. Потокобезопасность и память

- `gPayloadMutex` защищает `gSharedPayload`; создаётся в `main.cpp` до запуска задач.
- `ObjectManager::_mutex` защищает объекты, кэш значений и `_mocks`.
- Два мьютекса не вложены: `toPayload()`/`updatePayload()` берут `_mutex`, затем
  `objectReadTask` берёт `gPayloadMutex`. Порядок фиксирован, дедлока нет.
- `updatePayload()` и `update()` переиспользуют строки, чтобы снизить фрагментацию кучи.
- Watchdog в `objectReadTask` перезагружает устройство при свободной куче < 20 000 байт.
- `goingToSleep` переводит задачи в бесконечное ожидание перед глубоким сном; отправка
  в этом состоянии не выполняется.

---

## 8. Диагностика

| Что проверить | Как |
|---|---|
| Содержимое снимка | Serial-лог `[DevicePayload] HTTP send: {...}` в `httpTelemetryTask` |
| Доступность транспорта | Serial-логи `[HttpTransport] host=..., port=..., path=...`, `HTTP код: N` |
| Ответ сервера | Коды 200/201 — успех; иначе `[HttpTransport] Ошибка` |
| Состав переменных | `GET /api/nocode/variables?all=1` |
| Значение и мок | `POST /api/nocode/variables/set`, `POST /api/testing/mock` |
| Ручная отправка | `POST /api/transport/send` с телом `{"transport":"http"}` |

---

## 9. Известные ограничения

1. Автоматический опрос датчиков по таймеру не подключён: `readAll()` не вызывается.
2. `gWifiSendTrigger` не выставляется — внеочередная отправка недоступна.
3. `isOverridePayloadMode` не применяется к конвейеру (см. раздел 5).
4. Реализован только HTTP-транспорт; `sendPayloadMode` поддерживает единственное значение `0`.
5. Отправка выполняется синхронно в задаче и блокирует её до 10 с на каждый сервер.
6. `toPayload()` не применяет моки — после изменения числа объектов один цикл уходит
   без подмены, пока `updatePayload()` не восстановит приоритет моков.
7. `updatePayload()` распознаёт bool-мок только как `true`/`1`; значения `on`/`off`
   дают `false`, хотя `ObjectManager::getBool()` трактует `on` как `true`.

---

## 10. Связанные документы

- [architecture.md](architecture.md) — общая архитектура и модель задач.
- [configuration.md](configuration.md) — секции конфигурации и файлы LittleFS.
- [api.md](api.md) — маршруты управления переменными и ручной отправки.
- [modules.md](modules.md) — карта модулей `lib/`.
- ReadMe модулей: [DevicePayload](../lib/DevicePayload/ReadMe.md),
  [ObjectManager](../lib/ObjectManager/ReadMe.md),
  [RTOSManager](../lib/RTOSManager/ReadMe.md).
