# Active Context

**Дата:** 2026-11-03 (обновлено)

## 1. Текущий фокус

Синхронизация документации и Memory Bank с фактическим состоянием проекта. Релиз
шаблона **`v1.1.0`** выпущен 2026-10-28: коммит `b5095e7`, ветка `main` и тег `v1.1.0`
отправлены на `origin`; релизная сборка из чистого дерева (`pio run` +
`pio run -t buildfs`) — `SUCCESS`. Основная работа текущего этапа — документация:
устранены расхождения по зависимостям и лицензиям, драйверу OLED (`HT_SSD1306Wire`),
флагам сборки, месту хранения конфигурации и фантомным сущностям.

Состояние на 2026-11-03:

- Версия в дереве `data/config/version.json` — `28.10.2026.15.20`.
- Smoke-тест API на `192.168.1.139` — `PASS=35 FAIL=0` (включая пять проверок
  валидации имён); повторно подтверждён 2026-11-03 после прошивки
  (`tmp/verify/smoke_after_flash_20261103.log`); состояние устройства восстановлено.
- `POST /api/system/restart` отдаёт `200` примерно за 24 мс (блокирующий `delay(1000)`
  убран; перезагрузка — отдельной задачей FreeRTOS).
- Web UI: вкладки Общее, Wi-Fi, Задержки, Интеграции, Объекты, Переменные, Пример;
  вкладка «Переменные» включает объекты `relay` и `var_*`.
- Открыто: описание репозитория и topics на GitHub; UI-риски («Сохранить все»,
  hamburger). Живые проверки выполнены 2026-11-03: `pio run` → `upload` по COM5 →
  `GET /api/system/status` (`uptime` сброшен) → smoke-тест API.

Детали релиза — `plan-archive.md`; история изменений — раздел 2 ниже.

Текущая задача 2026-10-27: разведены слои «запись» (`set`) и «маска чтения» (мок).
Приоритет мока сохранён: мок — оверлей чтения, `set` пишет действительное значение и
мок не снимает. API отдаёт `writable`, `rawValue`, `rawValid`; UI показывает
эффективное значение с пометкой «мок» и «факт: …», а управление — только для `writable`.
Код, документация и сборка готовы (версия `27.10.2026.13.58`). Прошивка выполнена
2026-10-27 по `COM5`: `upload` — `SUCCESS` (34.73 с), `uploadfs` — `SUCCESS` (40.21 с),
устройство перезагрузилось. Smoke-тест на `192.168.1.139` — `PASS=30 FAIL=0`.
Сценарий «set под моком» подтверждён на железе: `set` вернул `mockActive:true`,
`value` осталась моком (`99.90`), `rawValue` стал `42.50`; после `mock/clear`
`value` стала `42.50`. Коды `404`/`400` проверены. Состояние восстановлено:
`temperature=25.0`, `relay1=false`, мок снят. Задача закрыта.

Новая задача 2026-10-27: включение/выключение объектов из UI (Вариант B). Добавлен
точечный `POST /api/nocode/objects/enable` — без пересоздания набора, в отличие от
`/replace`. Capability `setEnabled()` в `AbstractDeviceObject` (дефолт `false`,
`true` у `VarFloat/VarBool/Relay`); `ObjectManager::setObjectEnabled()` выключает
объект с очисткой его значений из кэша и защитой от выключения включённого реле
(`409`), а при включении вызывает `begin()` и `flushValuesToCache()`. Вкладка
«Переменные»: колонка «Вкл.» стала чекбоксом. Версия `27.10.2026.15.29`:
сборка FW — `SUCCESS` (22.67 с), FS — `SUCCESS` (7.31 с); прошивка по `COM5` —
`SUCCESS` (35.09 и 40.25 с); smoke-тест — `PASS=30 FAIL=0`. Живая проверка:
`temp1` выключается/включается (`200`), выключение включённого `relay1` → `409`,
обесточенного → `200`; `GET /variables` без `?all` скрывает выключенные объекты.
Состояние восстановлено (`relay1` и `temp1` включены, `relay1=false`,
`temperature=25.0`). Задача закрыта. Документация (`docs/api.md`,
`configuration.md`, `extending.md`, `modules.md`, `data-pipeline.md`,
`testing-report.md`), `README.md` и Memory Bank синхронизированы; подготовлен коммит.

Текущая задача 2026-10-28: **подготовка релиза шаблона `v1.1.0`.** Полный план,
блокеры и критерии приёмки — в `plan.md`, раздел R. Состояние на 2026-10-28:

- **B1 закрыт.** Smoke-скрипт починен под PowerShell 5.1 (`ConvertTo-Json -InputObject`
  вместо пайпа), отладочный `Write-Host "DEBUG ..."` удалён, добавлены 5 тестов
  валидации имён (всего 35). Зелёные прогоны `PASS=35 FAIL=0`:
  `tmp/verify/smoke_release_1110.log`, `tmp/verify/smoke_after_restart_fix.log`.
  Состояние устройства после прогонов восстановлено (`relay1=false`,
  `temperature=25.0`, моки сняты).
- **Фикс `POST /api/system/restart` собран и проверен на железе.** Блокирующий
  `delay(1000)` заменён одноразовой задачей FreeRTOS `sysRestartTask`
  (`vTaskDelay(300 мс)` → `ESP.restart()`); ответ `200` приходит за 24 мс вместо
  таймаута ~12 с, `uptime` сбрасывается 37 → 7, smoke после перезагрузки зелёный.
- **`CHANGELOG.md` перестроен:** `[Unreleased]` и `[1.1.0] — 2026-10-24` объединены
  в `## [1.1.0] — 2026-10-28` (решение пользователя), добавлены разделы
  «Исправлено» и «Известные ограничения».
- **Добавлена «Процедура релиза»** — `docs/development.md` §11, ссылка из `README.md`.

**Релиз `v1.1.0` выпущен 2026-10-28:** коммит `b5095e7`, `main` запушен,
тег `v1.1.0` создан и отправлен на `origin`. Релизная сборка из чистого дерева —
`pio run` + `pio run -t buildfs` `SUCCESS` (`EXIT=0`, `tmp/verify/build_release.out`),
артефакты `bin/10-2026/28-10-2026/` соответствуют версии `28.10.2026.15.20`,
`git status` чистый. Smoke-тест после прошивки — `PASS=35 FAIL=0`.

OLED проверен на устройстве — замечаний нет (Y2 закрыт 2026-10-28).
Релиз на GitHub автоматизирован: `.github/workflows/release.yml` собирает
frontend + прошивку и создаёт Release по тегу `v*`; для существующего тега
`v1.1.0` запуск выполняется вручную через `workflow_dispatch` во вкладке Actions.
Осталось: заполнить описание репозитория и topics на GitHub (вручную).

## 2. Хронология изменений

- 2026-10-28: **исправлен `POST /api/system/restart` и починен smoke-скрипт.**
  В `lib/API/src/SystemAPI.cpp` блокирующий `delay(1000)` в async-обработчике
  заменён одноразовой задачей FreeRTOS `sysRestartTask` (`vTaskDelay(300 мс)` →
  `ESP.restart()`); ответ `200 {"status":"ok","msg":"restarting"}` уходит сразу.
  Проверено на устройстве: 24 мс вместо таймаута ~12 с, `uptime` сброшен 37 → 7,
  smoke после перезагрузки — `PASS=35 FAIL=0`. В `scripts/api_smoke_test.ps1`
  все ветки сериализации переведены на `ConvertTo-Json -InputObject`, отладочный
  `Write-Host` удалён, добавлены 5 тестов валидации имён (всего 35). Сборка FW —
  `SUCCESS` (21.58 с), прошивка по COM5 — `SUCCESS` (34.86 с).

- 2026-10-28: **добавлена лицензия MIT.** Создан `LICENSE` (`Copyright (c) 2026
  ArkHarKharon`), раздел «Лицензия» в `README.md` переписан с «внутренний шаблон»
  на MIT со ссылкой на `LICENSE`; в `docs/development.md` добавлен §10 «Лицензия и
  сторонние компоненты» — таблица лицензий зависимостей (`ArduinoJson`, Adafruit
  BusIO, Heltec ESP32 Dev-Boards — MIT; Adafruit ADS1X15/GFX — BSD;
  `ESPAsyncWebServer`, `AsyncTCP` (`mathieucarbou`) — LGPL-3.0; ядро Arduino —
  LGPL-2.1; ESP-IDF — Apache-2.0), правила для патчей и
  требование прикладывать ссылку на исходники к бинарным релизам. Запись добавлена
  в `CHANGELOG.md` (`[Unreleased]`). Пункт Y1 плана релиза закрыт.

- 2026-10-28: **добавлен замер времени всех этапов деплоя.** Новый скрипт
  `scripts/deploy_measure.ps1` выполняет полный цикл (frontend build → `pio run`
  → upload FW → buildfs → uploadfs), замеряет каждый этап `Stopwatch` и пишет
  `timings.md`, `timings.json`, `deploy.log` и логи этапов в `tmp/deploy/<timestamp>/`.
  Параметры: `-UploadPort` (по умолчанию COM5), `-NoUpload`, `-SkipFrontend`, `-OutDir`.
  Реальный прогон 2026-10-28 на `192.168.1.139` (COM5): frontend build 0.55 с,
  firmware build 19.90 с, firmware upload 34.68 с, filesystem build 7.59 с,
  filesystem upload 40.58 с; сумма по этапам 103.30 с, полное время запуска 103.84 с,
  `EXIT=0`. Версия после деплоя — `28.10.2026.12.20`; устройство перезагрузилось
  (uptime сброшен), smoke-тест API — `PASS=30 FAIL=0`
  (`tmp/verify/smoke_after_1220.log`). Документация обновлена: `docs/development.md`
  §2.6, `README.md`, `CHANGELOG.md`.


- 2026-10-27: **включение/выключение объектов из UI (Вариант B).** Новый эндпоинт
  `POST /api/nocode/objects/enable` меняет `enabled` точечно и сохраняет в
  `objects.json`; при выключении значения убираются из кэша (иначе `toPayload()`
  продолжал бы их публиковать), при включении вызывается `begin()`. Выключить
  включённое реле нельзя — `409`, чтобы нагрузка не осталась под напряжением без
  управления. UI: чекбокс в колонке «Вкл.» с откатом при отказе. Версия
  `27.10.2026.15.27`.

- 2026-10-27: **разведены слои «запись» и «маска» в API и UI вкладки «Переменные».**
  Решение: приоритет мока сохраняется — мок остаётся маской на чтении, `set` пишет
  действительное значение и мок не снимает. Backend: `writable()` в `AbstractDeviceObject`
  (дефолт `false`, `true` у `VarFloat/VarBool/Relay`); `ObjectManager::hasObject()`,
  `isWritable()`, `getRawFloat()`, `getRawBool()`; в `getVariablesJSON` добавлены
  `writable`, `rawValue`, `rawValid`; `POST /api/nocode/variables/set` возвращает
  `404/403/400/500` и `mockActive:true` при записи под моком. Frontend: «Значение» —
  read-only текст с бейджем «мок» и строкой «факт: …», новая колонка «Задание»
  с управлением только для `writable`, предупреждение при записи под моком.
  Документация обновлена (`docs/api.md`, `docs/data-pipeline.md` §4.2 и §9,
  `CHANGELOG.md`). Сборка прошивки — `SUCCESS` (28.50 с); версия после `npm run build`
  и `buildfs` — `27.10.2026.13.58`.

- 2026-10-25: **исправлены замечания по отображению переменных и Web UI.**
  `OledManager::renderVariablePage` теперь выводит человекочитаемое имя как заголовок
  (с транслитерацией кириллицы в латиницу), не дублирует ключ переменной, рисует значение
  крупным шрифтом `ArialMT_Plain_24` с y=20, а unit и индикатор страницы — в футере на y=50
  (ранее y=54 мог обрезаться/перекрываться). Во фронтенде фильтр вкладки «Переменные»
  расширен типом `relay`, поэтому `relay1` появляется в списке. Проверено: `data/bundle.js`
  содержит `e.type===\`relay\``; API `GET /api/nocode/variables?all=1` возвращает `relay1`
  и `temperature` с `name`/`unit`. Сборка `pio run` — `SUCCESS`; FW и FS залиты на
  `192.168.1.139`, `/api/system/status` отвечает, версия `25.10.2026.20.29`.
  Отдельно исправлена конфигурация объекта `relay1`: пин `25` (недоступен на ESP32-S3
  в variant `heltec_V4`) заменён на `5` в `data/config/objects.json`, FS перезалит —
  это устраняет предупреждения `__pinMode(): Invalid pin selected` и
  `gpio_set_level(...): GPIO output gpio_num error`. Физическое подключение реле должно
  соответствовать GPIO 5; при другой распайке нужно указать фактический пин.

- 2026-10-25: **живая проверка ротации OLED пройдена.** Прошивка залита в плату
  (`pio run -t upload`, `SUCCESS`, 34.28 с), устройство `192.168.1.139` отвечает по API.
  При старте зафиксирован лог `[OledManager] Страниц переменных: 2 (version=1)` —
  собраны 2 страницы переменных (`relay1`, `temp`) + системная. Под нагрузкой через
  `POST /api/testing/mock` значения менялись на `temp=42.5`, `relay1=true`; устройство
  осталось стабильным (uptime рос, heap ~230 КБ, перезагрузок нет, `taskCount=15`).
  После `POST /api/testing/mock/clear` значения вернулись к живым (`temp=60.00`,
  `relay1=false`, `isMocked=false`). Захват serial: 120 с без сбоев и ресетов.
  После принудительного сброса через RTS зафиксирован холодный старт и строка
  `[OledManager] Страниц переменных: 2 (version=1)` — кэш страниц строится корректно.
  Замечание: при инициализации `relay1` в логе есть `__pinMode(): Invalid pin selected`
  и `gpio_set_level(227): GPIO output gpio_num error` — пин 25 невалиден для данной
  платы (наследие конфигурации объекта, не связано с OLED). Визуальную ротацию на
  стекле нужно подтвердить глазами: дистанционно видно только счётчик страниц.

- 2026-10-25: реализована динамическая ротация OLED-экрана. `OledManager::updateDisplay()`
  теперь циклически показывает системную страницу и по одной переменной `ObjectManager`
  каждые 5 с (`PAGE_ROTATE_MS = 5000`). Метаданные страниц кэшируются в `OledManager`
  и перестраиваются только при изменении `ObjectManager::structureVersion()`; значения
  читаются вживую каждый кадр через `getFloat()`/`getBool()`. В `ObjectManager` добавлены
  потокобезопасный `getVariablesSnapshot()` и счётчик `_structureVersion`. Сборка
  `pio run` — `SUCCESS` (16.30 с).

- 2026-10-25: устранена жалоба «во вкладке „Переменные“ не появляется список —
  пишет „Загрузка...“». Причина: у клиентских запросов не было таймаута (зависшее
  соединение ESP32 оставляло таблицу в исходном состоянии), а статика SPA
  отдавалась с `Cache-Control: max-age=86400`, поэтому после прошивки браузер до
  суток мог использовать старый `bundle.js`. Исправлено: `fetchWithTimeout()`
  (`AbortController`, 10 с) для конфигурации и всех API-вызовов, кнопка «Повторить»
  в строке ошибки загрузки переменных (`frontend/src/api.js`,
  `frontend/src/main.js`); `Cache-Control: no-cache` для `/`, `bundle.js`,
  `style.css` и fallback-маршрута (`lib/HttpServer/src/HttpServer.cpp`).
  Выполнен полный деплой `25.10.2026.19.05`: `frontend build` →
  `pio run -t buildfs` → `uploadfs` (40.12 с) → `upload` (34.27 с) — `EXIT=0`.
  Проверка после перезагрузки: `/config/version.json` = `25.10.2026.19.05`;
  заголовки `/` и `/bundle.js` содержат `Cache-Control: no-cache`; headless Edge
  рендерит `#variablesBody` со строкой `temp1`; smoke-тест API — `PASS=30 FAIL=0`
  (`tmp/verify/live/smoke_19_05.log`).
- 2026-10-25: выполнен финальный полный деплой версии `25.10.2026.18.37`
  (`frontend build`, `upload`, `buildfs`, `uploadfs` — `EXIT=0`), устройство
  перезагрузилось, smoke-тест API — `PASS=30 FAIL=0`
  (`tmp/verify/live/smoke_release_18_37.log`). Вкладка «Переменные» проверена
  headless-браузером Edge (`--dump-dom`): меню `data-tab="variables"` присутствует,
  `#variablesBody` содержит строку `temp1` с полями значения и действий. `relay1`
  отсутствует намеренно: `renderVariables()` фильтрует только `var_float`/`var_bool`
  (`frontend/src/main.js:102-103`). В `docs/data-pipeline.md` добавлена заметка о том,
  что `objectReadTask` не вызывает `requestSend()` безусловно; в `CHANGELOG.md`
  интервал периодической отправки уточнён до 30 000 мс.
- 2026-10-25: стабилизирован конвейер данных (P0). `RTOSManager::objectReadTask` теперь
  вызывает `ObjectManager::readAll()` в каждом цикле и ждёт `gObjectReadTrigger`
  (таймаут `objectsReadTimeoutMs`); после публикации снимка вызывает `requestSend()`
  (`gWifiSendTrigger`). `ObjectManager` получил `_structureDirty`/`consumeStructureDirty()`
  и единые `resolveFloatLocked()`/`resolveBoolLocked()`, используемые в `toPayload()`,
  `updatePayload()`, `getFloat()`, `getBool()`. Мьютекс `_mutex` теперь защищает
  `_objects` в `readAll`, `addObject`, `removeObject`, `setGlobalFloat/Bool`, `countEnabled`,
  `toJSON`. `ObjectsAPI` и `TestingAPI` вызывают `RTOSManager::requestDataUpdate()` после
  успешных изменений (add/delete/replaceAll/set, mock/set/clear, режим и файл overrided
  payload). В `objectReadTask` реализован `isOverridePayloadMode` с fallback на живые
  данные при пустом файле. Сборка `pio run` — `SUCCESS`; smoke-тест API на
  `192.168.1.139` — `PASS=30 FAIL=0` (`tmp/verify/smoke_pipeline_fix.log`).
  Живая проверка нового поведения выполнена 2026-10-25 на устройстве `192.168.1.139`:
  мгновенная отправка ~64 мс, режим подмены ON/OFF и fallback подтверждены.
  По итогам прогона исправлены два дефекта: безусловный `requestSend()` на каждом
  цикле (отправка каждые 15 с вместо 30 с) и двойное квотирование строк в
  `toJSONString()`. Прошивка с исправлениями залита (`EXIT=0`) и проверена повторно.
- 2026-10-25: выполнена гигиеническая реорганизация `lib/` без изменения архитектуры:
  `DebugManager` → `FlashDebug`, `HardwarePins` → `BoardPins`,
  `lib/Objects` → `lib/DeviceObjects`, `VarObject.hpp` → `VarObjects.hpp`,
  namespace `NoCodeAPI` → `ObjectsAPI`. Обновлены include-пути, README, `docs/` и Memory Bank.
- 2026-10-25: после переименований выполнена контрольная сборка `pio run` — `SUCCESS`
  за 16.69 с. PlatformIO обнаружил все 15 библиотек `lib/` (включая `FlashDebug`,
  `BoardPins`, `DeviceObjects`), ошибок include/namespace нет. Артефакты сборки
  скопированы в `bin/10-2026/25-10-2026/` (`bin/` в `.gitignore`).
- 2026-10-25: выполнена гигиена корня репозитория: удалены 44 файла `*.log`
  (~218 КБ) и `build.log.err`; `include/PatchForADS1X15.txt` перенесён в
  `scripts/patches/PatchForADS1X15.txt`, ссылка в `docs/development.md` обновлена.
  Корневой `README.md` и `docs/README.md` оставлены оба: быстрый старт и индекс
  документации соответственно. `include/PatchForLoRaMAC.txt` пока остаётся
  в `include/` (кандидат на симметричный перенос).
- 2026-10-25: выполнена полная сборка и заливка версии `25.10.2026.13.57`.
  `npm run build`, `pio run`, `upload`, `buildfs` и `uploadfs` завершились успешно
  (`EXIT=0`), hash verified, hard reset. После перезагрузки `uptime` сброшен,
  устройство доступно на `192.168.1.139`; smoke-тест API — `PASS=30 FAIL=0`
  (`tmp/verify/smoke_after_deploy.log`). Артефакты:
  `bin/10-2026/25-10-2026/Device_FW_25.10.2026.13.57.bin`
  (SHA-256 `7CB4CB6F1DB95C2187CC60D33A765940A2E0DE239CAA70FF2D149E41124141E9`)
  и `Device_FS_25.10.2026.13.57.bin`
  (SHA-256 `B8272EE2C7F07092C7359238DE021CFE6CE512D7109FCD78A2B8DC9F23D621C8`).
  Полный лог развёртывания: `tmp/verify/deploy.out.log`.
  Замечание: `Device_FW_25.10.2026.13.57.bin` имеет время сборки 13:01:57 —
  PlatformIO переиспользовал неизменённый бинарник, содержимое соответствует коду.
- 2026-10-25: добавлен документ `docs/data-pipeline.md` — сквозное описание
  конвейера данных: сбор состояния `ObjectManager`, моки, сборка снимка
  `toPayload`/`updatePayload`, публикация `gSharedPayload` под `gPayloadMutex`,
  отправка `httpTelemetryTask`/`TransportAPI`, сериализация и HTTP. Зафиксированы
  фактические ограничения: `readAll()` не вызывается из задач, `gWifiSendTrigger`
  никто не выставляет (отправка только по интервалу), `isOverridePayloadMode`
  не применяется к конвейеру, транспорт только HTTP. Ссылки добавлены в
  `docs/README.md`, `docs/architecture.md`, `docs/modules.md`; уточнена
  формулировка в `docs/configuration.md`.
- 2026-10-25: реализована вкладка «Переменные» в веб-интерфейсе. Добавлены
  `POST /api/nocode/objects/add` и `POST /api/nocode/objects/delete` в
  `lib/API/src/ObjectsAPI.cpp`; `GET /api/nocode/variables` принимает `?all=1`
  и возвращает все объекты с полем `enabled`. `ObjectManager::getVariablesJSON`
  получил параметр `includeDisabled`, при удалении объекта очищается мок.
  Frontend: таблица переменных, запись значения, мок/снятие мока, добавление
  и удаление; обновлены `frontend/index.html`, `src/main.js`, `src/api.js`,
  `src/config.js`, `src/style.css`, документация `docs/api.md`.
- 2026-10-25: зафиксировано ограничение среды выполнения: оболочка прерывает
  команды примерно через 30 с. Длительные операции (`run --target upload`,
  `uploadfs`, `erase`, полная сборка) запускаются в фоне с логом и последующим
  опросом; это ограничение инструмента, не дефект проекта. Уже проявилось при
  `upload` (обрыв на 73 %, успешный фоновый повтор за 34 с).
- 2026-10-25: проверено обновление файловой системы на COM5. `buildfs` — успех
  (7.07 с, в образ включён маркер `/_fs_update_probe.txt`); `uploadfs` — успех
  за 40.00 с, hash verified, hard reset. После загрузки `uptime` сброшен,
  устройство доступно на `192.168.1.139`; маркер отдаётся по HTTP с ожидаемым
  содержимым; все секции конфига, объекты, переменные и остальные файлы совпали
  с baseline; версия осталась `24.10.2026.20.44`. Артефакт:
  `bin/10-2026/25-10-2026/Device_FS_24.10.2026.20.44.bin`
  (SHA-256 `D60BF83A7BB6F6E412946EF55332544982F05117C7CAC080BE547AE47BB94BFA`,
  совпадает с `.pio/build/heltec_wifi_lora_32_V4/littlefs.bin`). Логи и снимки:
  `tmp/fs_update/buildfs.out.log`, `tmp/fs_update/uploadfs.out.log`,
  `tmp/fs_update/baseline.json`, `tmp/fs_update/post.json`. Smoke-тест API после
  `uploadfs` — `PASS=30 FAIL=0` (`tmp/fs_update/smoke_after_fs.log`). Локальный
  маркер удалён; на устройстве он останется до следующего `uploadfs`.

- Репозиторий опубликован на GitHub: `https://github.com/ArkHarKharon/ESP-Template`,
  ветка `main`, remote `origin` настроен по SSH, аутентификация через ключ `id_ed25519`.
- Создан каталог `docs/` с обзором, архитектурой, картой модулей, API, конфигурацией,
  разработкой, расширением и диагностикой.
- Создан `memory-bank/` с семью базовыми документами.
- Переписаны ReadMe модулей: `AppConfig`, `NVSStorage`, `DevicePayload`, `ObjectManager`,
  `HttpServer`, `OledManager`, `RTOSManager`, `FlashDebug`.
- Обновлён корневой `README.md`: добавлены ссылки на `docs/` и `memory-bank/`.
- Обновлён `CHANGELOG.md`: зафиксирована версия 1.1.0 с документацией и Memory Bank.
- Растровый ресурс логотипа перенесён в `lib/OledManager/include/OledLogo.hpp`;
  текущий код его не использует.
- Примеры и комментарии в `lib/DeviceObjects/include/AbstractDeviceObject.hpp` переведены
  на нейтральные имена (`temperature`, `humidity`, `relay1`).
- Подтверждена сборка и прошивка шаблона: `pio run`, `pio run --target upload`,
  `buildfs`, `uploadfs`; устройство стартует, AP `192.168.4.1:80` доступен.
- Исправлены две ошибки, найденные при проверке: схема `data/config/objects.json`
  и отсутствующая инициализация `gPayloadMutex` в `src/main.cpp`.
- 2026-10-24: на COM5 обнаружена прошивка стороннего проекта `SioTech` (Wi-Fi `Mila`,
  AP `SioTech`), а не шаблона. Устройство перепрошито шаблоном с полным стиранием
  flash/NVS (`erase`, `upload`, `uploadfs`); AP `Device-AP` на `192.168.4.1`,
  в Serial `Setup OK`, свободная куча ~234 KB.
- Подготовлен скрипт smoke-теста API: `scripts/api_smoke_test.ps1`
  (SystemAPI, ObjectsAPI, TestingAPI, TransportAPI, веб-ассеты).
- 2026-10-24: плата настроена с другого ПК на 2.4-ГГц SSID `SNR-CPE-94F7`,
  подключилась к LAN, IP `192.168.1.139` (STA, RSSI −49 дБм); AP `Device-AP`
  остаётся на `192.168.4.1`.
- 2026-10-24: smoke-тест API выполнен на `http://192.168.1.139` —
  `PASS=29 FAIL=0` (лог `api_smoke_test_20261024_195201.log`). Проверены
  SystemAPI, Config API, ObjectsAPI (чтение/запись), TestingAPI, TransportAPI,
  маршрутизация и веб-ассеты. В скрипт добавлено маскирование секретов в логах.
- 2026-10-24: frontend был заглушкой: `frontend/src/main.js` только загружал
  конфиг и писал его в console, поля форм не заполнялись, у `saveAllBtn` не было
  обработчика; настройка Wi-Fi через UI была невозможна — только через API.
  Дефект устранён; кликовая проверка UI выполнена 2026-10-25 (см. записи ниже).
- 2026-10-24: исправлен дефект маршрутизации `POST /api/testing/mock/clear`
  в `lib/API/src/TestingAPI.cpp` — подмаршрут регистрируется до префикса
  `/api/testing/mock`; добавлен комментарий-предупреждение.
- 2026-10-24: smoke-тест усилен проверками фактического состояния после mock/clear
  (`isMocked`, значение переменной); результат на устройстве — `PASS=30 FAIL=0`.
- 2026-10-24: реализован фронтенд: `frontend/src/main.js` заполняет формы из
  `/api/config?section=...`, сохраняет изменения и загружает объекты через
  `/api/nocode/objects`; `frontend/src/config.js` исправлен (endpoint объектов).
  Frontend собран Vite и залит в LittleFS (`uploadfs`), Wi-Fi-конфигурация
  сохранилась.
- 2026-10-25: живая проверка UI на `http://192.168.1.139` через Chrome/CDP:
  `ok=true`, 12/12 проверок PASS (`init_complete`, 6 пунктов меню, предзаполнение
  SSID/deviceName/timeouts, JSON объектов, скрытый hamburger, переключение вкладок,
  сохранение и восстановление deviceName, неизменность Wi-Fi после save all).
  Одноразовый скрипт проверки и скриншот находятся во временном каталоге и в
  репозиторий не добавлялись.
- 2026-10-25: по коду UI выявлены два риска: глобальная кнопка «Сохранить все»
  показывает общий успех даже при сбое отдельной секции; hamburger скрыт CSS и не
  имеет обработчика, адаптивных `@media` нет. Риски внесены в `progress.md`;
  живой проверкой не воспроизводились.
- 2026-10-25: проверено обновление прошивки на COM5. `pio run` — успех
  (RAM 14.1%, Flash 16.1%); `pio run --target upload` — успех за 34.33 с,
  hash verified, hard reset. Первая попытка была прервана 30-секундным лимитом
  оболочки на 73% и перезапущена в фоне — это ограничение инструмента, не дефект
  прошивки. После перезагрузки `uptime` сбросился, устройство доступно на
  `192.168.1.139`; все секции конфига, объекты, переменные и список файлов совпали
  с baseline; версия осталась `24.10.2026.20.44`. Артефакт:
  `bin/10-2026/25-10-2026/Device_FW_24.10.2026.20.44.bin` (SHA-256
  `B2B5382C5DCA5ABD3E1F2F5644E941A0524665F7F82D7BB522B32D6412D52472`).
  Логи: `tmp/fw_build.log`, `tmp/fw_upload2.out`; снимки состояния:
  `tmp/fw_update_baseline.json`, `tmp/fw_update_post.json`.
- 2026-10-25: после прошивки выполнен smoke-тест API — `PASS=30 FAIL=0`
  (`tmp/api_smoke_after_fw.log`); System/Config/NoCode/Testing/Transport и
  веб-ассеты работают. Serial-лог загрузки снять не удалось: `pio device monitor`
  требует интерактивный TTY; перезагрузка подтверждена сбросом `uptime` и успешным
  `GET /api/system/status`.
- 2026-10-25: при проверке restart выявлен риск: `POST /api/system/restart`
  не доставляет клиенту ответ `200` — запрос завершается таймаутом (~12 с), хотя
  устройство перезагружается (`uptime` сбрасывается). Вероятная причина —
  блокирующий `delay(1000)` в async-обработчике перед `ESP.restart()`; требуется
  отдельное исправление. Пункт отложен по запросу.

### 2026-11-03 — аудит документации и полный набор правок

Выполнен аудит документации и Memory Bank (`memory-bank/reports/audit_2026-11-03.md`).
Выявлено 3 × P0, 7 × P1, 5 × P2, 4 × P3; исправлены **все** пункты F1–F18 (§9 и §13 отчёта):

- **P0:** восстановлена рабочая спецификация платформы в `platformio.ini` (в дереве стояло
  `espressif32@7.0.1@7.0.1@7.0.1` — `pio run` падал с `VCSBaseException`); удалён дубль
  строки `testing-report.md` в `docs/README.md`; удалён несуществующий
  `PayloadSerializers` из `docs/modules.md`.
- **P1:** ссылка `include/README.md` → `docs/development.md` §3; версии зависимостей
  разделены («объявлено/установлено»); требование Node.js → `20.19+ / 22.12+`;
  убран шаг про `frontend/package.json`; `package-lock.json` добавлен в git.
- **P2:** дополнен список `.gitignore`, коды `403/409` в `docs/api.md` §6, описание
  `GET /api/nocode/objects`, пометки заготовок в `docs/architecture.md` §3, ограничение
  про `isOverridePayloadMode`, исторический размер бандла.
- **P3:** удалены логи из корня, профиль Edge из `tmp/verify/live/` (12.6 МБ), отладочные
  копии логов и скриптов.

Решения: D1 — запинка платформы снята (как в `v1.1.0`); D2 — единственный источник
открытых вопросов — `activeContext.md` §3; D3 — `lib_deps` на точных версиях
(`2.1.7 / 7.4.3 / 3.6.0 / 2.6.2`).

Проверка на железе 2026-11-03 (COM5): `pio run` — `SUCCESS` (61.05 с, `tmp/audit_pio_run3.log`);
`upload` — `SUCCESS` (34.78 с, `Hash of data verified`, hard reset,
`tmp/upload_verify_20261103.log`); `GET /api/system/status` — `200`, `uptime` сброшен,
`taskCount=15`, `freeHeap=229996`; smoke-тест API — `PASS=35 FAIL=0`
(`tmp/verify/smoke_after_flash_20261103.log`).

Дополнительно подготовлена оценка состояния проекта
(`memory-bank/reports/state_assessment_2026-11-03.md` + `.docx`): итог ≈ 8/10 как шаблон
и ≈ 5,5/10 как основа для production; ключевые риски — отсутствие автотестов и
CI-проверки сборки, API без аутентификации.

## 3. Открытые вопросы

1. Нужна ли синхронизация секций `AppConfig` в JSON-файлы LittleFS (сейчас только NVS)?
2. Политика совместимости версий frontend/прошивки описана в `README.md` и
   `docs/development.md` §11; требуется закрепить и автоматизировать.
3. Нужны ли требования к энергопотреблению и DeepSleep в документации?
4. Какие типы объектов добавить в шаблон следующими (например, NTC, датчик давления, Modbus)?

## 4. Следующие шаги

1. [x] Прогнать HTTP API на реальной плате (`PASS=29 FAIL=0`, IP `192.168.1.139`).
2. [x] Исправить веб-интерфейс: заполнение форм из конфига, обработчики сохранения,
   индикация результата.
3. [x] Проверить UI визуально/кликами в браузере (Chrome CDP, 12/12 PASS).
4. [x] Проверить обновление прошивки на устройстве (2026-10-25, успешно).
5. [x] Проверить обновление файловой системы на устройстве (2026-10-25:
   `buildfs`/`uploadfs` успешны, маркер доставлен, конфиг и файлы сохранились,
   smoke `PASS=30 FAIL=0`). При следующем изменении `data/` выполнить `uploadfs`,
   чтобы убрать тестовый маркер с устройства.
6. Рассмотреть аутентификацию API и маскирование секретов в ответах конфига.
7. [x] Добавить вкладку frontend для управления переменными (`var_float`/`var_bool`).
8. [x] Проверить вкладку «Переменные» на реальной плате: после деплоя
   `25.10.2026.19.05` headless Edge рендерит `#variablesBody` со строкой `temp1`,
   smoke-тест API — `PASS=30 FAIL=0`.
9. Поддерживать документацию и Memory Bank в актуальном состоянии.
10. [x] Устранить пробелы конвейера данных (см. `docs/data-pipeline.md`, раздел 9):
    подключить периодический `readAll()`, выставлять `gWifiSendTrigger` при изменении
    значений, применить `isOverridePayloadMode` в `objectReadTask` и согласовать
    обработку моков между `toPayload()`/`updatePayload()` и `getBool()`.
    Выполнено 2026-10-25: сборка `SUCCESS`, smoke `PASS=30 FAIL=0`; живая проверка
    на устройстве после прошивки — в следующем шаге.
11. [x] Доставка ответа `POST /api/system/restart` исправлена 2026-10-28 (200 за ~24 мс).
12. Устранить риски UI: общий успех «Сохранить все» при сбое секции; hamburger без
    обработчика (адаптивный `@media (max-width: 768px)` для меню уже есть).
    [x] Зависание вкладки «Переменные» на «Загрузка...» устранено в `25.10.2026.19.05`.
13. Заполнить описание репозитория и topics на GitHub.
