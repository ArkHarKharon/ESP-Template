# Progress

## 1. Что работает

- Шаблон **`v1.1.0`** выпущен 2026-10-28: коммит `b5095e7`, ветка `main` и тег `v1.1.0`
  на `origin`; релизная сборка из чистого дерева — `SUCCESS`; smoke-тест
  `PASS=35 FAIL=0`; релиз автоматизирован через `.github/workflows/release.yml`.

- 2026-11-03: полный цикл проверки на плате (COM5) — `pio run` `SUCCESS` (61.05 с),
  `upload` `SUCCESS` (34.78 с, `Hash of data verified`), `GET /api/system/status` —
  `uptime` сброшен; smoke-тест API `PASS=35 FAIL=0`
  (`tmp/verify/smoke_after_flash_20261103.log`). Документация и Memory Bank
  синхронизированы с кодом по аудиту `memory-bank/reports/audit_2026-11-03.md`.

- Лицензия проекта определена: **MIT** (`LICENSE`, `Copyright (c) 2026 ArkHarKharon`).
  Раздел «Лицензия» в `README.md`, `docs/README.md` и таблица зависимостей в
  `docs/development.md` §10 (MIT / BSD-2-Clause / LGPL-3.0), правила для патчей и
  бинарных релизов. `CHANGELOG.md` (`[Unreleased]`) обновлён; пункт Y1 плана релиза
  закрыт.

- Пример полного деплоя с замером времени: `scripts/deploy_measure.ps1` выполняет
  frontend build → `pio run` → upload FW → buildfs → uploadfs, замеряет каждый этап
  `Stopwatch` и пишет отчёты в `tmp/deploy/<timestamp>/` (`timings.md`,
  `timings.json`, `deploy.log`, логи этапов). Пример реального прогона 2026-10-28 (COM5):
  суммарно 103.30 с по этапам, 103.84 с полного времени, `EXIT=0`; версия
  `28.10.2026.12.20`, smoke-тест `PASS=30 FAIL=0`.


- Сборка прошивки через PlatformIO; патчи применяются автоматически.
- Сборка frontend и подготовка ассетов в `data/` с gzip-сжатием.
- Старт устройства, точка доступа и веб-интерфейс на `192.168.4.1:80`.
- Конфигурация секций в NVS и их загрузка/сохранение.
- Загрузка объектов из `objects.json` и регистрация типов.
- Телеметрия по HTTP и ручная отправка.
- OLED-интерфейс, задачи FreeRTOS, watchdog.
- Динамическая ротация OLED: системная страница и по одной переменной `ObjectManager`
  каждые 5 с; метаданные кэшируются по `structureVersion()`, значения читаются вживую.
  Реализованы `ObjectManager::getVariablesSnapshot()` и `structureVersion()`.
- Документация `docs/` и Memory Bank.
- Контрольная сборка `pio run` после переименований (`FlashDebug`, `BoardPins`,
  `DeviceObjects`, `ObjectsAPI`) — `SUCCESS`, 16.69 с, без ошибок include/namespace.
- Очищенное состояние шаблона зафиксировано в git.
- Репозиторий опубликован на GitHub: `https://github.com/ArkHarKharon/ESP-Template`
  (ветка `main`, remote `origin` по SSH).
- Wi-Fi настроен через API: плата подключена к 2.4-ГГц LAN, IP `192.168.1.139`.
- HTTP API проверен smoke-тестом на реальной плате: `PASS=29 FAIL=0`
  (`scripts/api_smoke_test.ps1`, лог `api_smoke_test_20261024_195201.log`);
  после исправлений повторно — `PASS=30 FAIL=0`
  (лог `api_smoke_test_20261024_204713.log`).
- 2026-10-28: smoke-скрипт починен под PowerShell 5.1 (`ConvertTo-Json -InputObject`
  вместо пайпа), отладочный вывод удалён, добавлены 5 тестов валидации имён;
  зелёные прогоны `PASS=35 FAIL=0` (`tmp/verify/smoke_release_1110.log`,
  `tmp/verify/smoke_after_restart_fix.log`).
- 2026-10-28: `POST /api/system/restart` доставляет клиенту `200` без таймаута
  (24 мс вместо ожидания ~12 с): блокирующий `delay(1000)` в async-обработчике
  заменён одноразовой задачей FreeRTOS с задержкой 300 мс; `uptime` сбрасывается,
  smoke после перезагрузки — `PASS=35 FAIL=0`.
- Веб-интерфейс заполняет формы из `/api/config` и отправляет изменения;
  объекты читаются через `/api/nocode/objects`.
- Вкладка «Переменные»: просмотр `var_float`/`var_bool`, запись значения,
  мок/снятие мока, добавление и удаление объектов. API:
  `POST /api/nocode/objects/add`, `POST /api/nocode/objects/delete`,
  `GET /api/nocode/variables?all=1`. Сборка прошивки и frontend проходит.
- 2026-10-27: слои «запись» и «маска» разведены в API и UI. `writable()` в
  `AbstractDeviceObject` (дефолт `false`; `true` у `relay`, `var_float`, `var_bool`);
  `getVariablesJSON` отдаёт `writable`, `rawValue`, `rawValid` рядом с эффективным
  `value`; `set` возвращает `404/403/400/500` и `mockActive:true` при записи под моком.
  Вкладка «Переменные»: read-only «Значение» с бейджем «мок» и строкой «факт: …»,
  отдельная колонка «Задание» только для `writable`. `pio run` — `SUCCESS` (16.87 с),
  `buildfs` — `SUCCESS` (7.37 с), версия `27.10.2026.13.58`,
  артефакты в `bin/10-2026/27-10-2026/`. Прошивка выполнена 2026-10-27 по `COM5`:
  `pio run -t upload --upload-port COM5` — `SUCCESS` (34.73 с), `uploadfs` — `SUCCESS`
  (40.21 с). Smoke-тест `scripts/api_smoke_test.ps1` на `192.168.1.139` — `PASS=30 FAIL=0`.
  Сценарий «set под моком» подтверждён: `200 {"status":"ok","mockActive":true}`,
  `value=99.90` (мок), `rawValue=42.50`; после `mock/clear` `value=42.50`.
  Коды ошибок `404`/`400` проверены; состояние восстановлено (`temperature=25.0`,
  `relay1=false`, мок снят). Задача закрыта.
- 2026-10-27: реализовано включение/выключение объектов из UI (Вариант B).
  Новый точечный эндпоинт `POST /api/nocode/objects/enable` (без пересоздания
  набора, в отличие от `/replace`); `setEnabled()` в `AbstractDeviceObject`
  (дефолт `false`, `true` у `relay`, `var_float`, `var_bool`);
  `ObjectManager::setObjectEnabled()` очищает значения выключенного объекта из
  кэша и вызывает `begin()` при включении; выключить включённое реле нельзя —
  `409`. UI: колонка «Вкл.» стала чекбоксом с откатом при отказе. Версия
  `27.10.2026.15.29`: FW — `SUCCESS` (22.67 с), FS — `SUCCESS` (7.31 с);
  прошивка по `COM5` — `SUCCESS` (35.09 и 40.25 с); smoke-тест — `PASS=30 FAIL=0`.
  Живая проверка подтвердила `200` при включении/выключении `temp1`, `409` при
  выключении включённого `relay1`, `200` для обесточенного реле, `404`/`400`
  для несуществующего объекта и неверного тела; `GET /variables` без `?all`
  скрывает выключенные объекты. Состояние восстановлено.
- Живая проверка UI в Chrome через CDP на `http://192.168.1.139` (2026-10-25):
  12/12 проверок PASS, ошибок нет; подтверждены предзаполнение форм, переключение
  всех вкладок, сохранение/восстановление `deviceName`, неизменность Wi-Fi.
- Обновление прошивки проверено на реальной плате (2026-10-25, COM5):
  `pio run` + `pio run --target upload` успешны, hash verified, hard reset.
  Устройство перезагрузилось (uptime сброшен), доступно на `192.168.1.139`;
  NVS-конфигурация, объекты, переменные и файлы LittleFS совпали с baseline;
  версия осталась `24.10.2026.20.44`. Smoke-тест API после обновления —
  `PASS=30 FAIL=0` (`tmp/api_smoke_after_fw.log`).

- Обновление файловой системы проверено на реальной плате (2026-10-25, COM5):
  `buildfs` — 7.07 с, `uploadfs` — 40.00 с, hash verified, hard reset. Маркер
  `/_fs_update_probe.txt` доступен по HTTP; конфиг, объекты, переменные и
  остальные файлы совпали с baseline; версия `24.10.2026.20.44`; smoke-тест
  после обновления — `PASS=30 FAIL=0` (`tmp/fs_update/smoke_after_fs.log`).

- Полная сборка и заливка версии `25.10.2026.13.57` проверена на реальной плате
  (2026-10-25, COM5): `npm run build`, `pio run`, `upload`, `buildfs` и `uploadfs`
  успешны (`EXIT=0`), hash verified, hard reset. После перезагрузки устройство
  доступно на `192.168.1.139`, smoke-тест API — `PASS=30 FAIL=0`
  (`tmp/verify/smoke_after_deploy.log`). Артефакты:
  `bin/10-2026/25-10-2026/Device_FW_25.10.2026.13.57.bin` (SHA-256
  `7CB4CB6F1DB95C2187CC60D33A765940A2E0DE239CAA70FF2D149E41124141E9`) и
  `Device_FS_25.10.2026.13.57.bin` (SHA-256
  `B8272EE2C7F07092C7359238DE021CFE6CE512D7109FCD78A2B8DC9F23D621C8`).
  Тестовый маркер `/_fs_update_probe.txt` в новый образ не включался.
  Лог развёртывания: `tmp/verify/deploy.out.log`.

- Конвейер данных стабилизирован (2026-10-25): `objectReadTask` опрашивает датчики
  через `readAll()` каждый цикл и по триггеру `gObjectReadTrigger`; после публикации
  снимка выставляет `gWifiSendTrigger`; моки применяются единообразно в `toPayload()`,
  `updatePayload()`, `getFloat()` и `getBool()`; `isOverridePayloadMode` подставляет
  `overridedPayload.json` с fallback на живые данные; API-изменения вызывают
  `RTOSManager::requestDataUpdate()`. Сборка `SUCCESS`, smoke `PASS=30 FAIL=0`
  (`tmp/verify/smoke_pipeline_fix.log`).

- Живой E2E конвейера на прошитом устройстве `192.168.1.139` (2026-10-25):
  - Периодическая отправка: 1 отправка за 25 с (темп `wiFiTxIntervalMs` = 30 с).
  - Мгновенная отправка после `POST /api/nocode/variables/set`: payload с новым
    значением получен через ~64 мс.
  - `isOverridePayloadMode=true`: устройство отправляет mock-payload
    (`{"temperature":12.3,"relay1":true,"e2e_marker":"override","nested":{"a":1}}`).
  - `isOverridePayloadMode=false`: fallback на живые данные
    (`{"temperature":25.0000,"relay1":false}`), отправка немедленная.
  - Приёмник телеметрии — локальный HTTP-сервер на `192.168.1.190:8099`
    (`POST /api/v1/e2e/telemetry`); после проверок интеграции возвращены в пустой
    список, приёмник остановлен.
  - UI-ассеты отдаются: `/` 200 (8506 B), `/bundle.js` 200 (10554 B),
    `/style.css` 200 (2746 B); `/api/nocode/variables` возвращает обе переменные.
  - Найдены и исправлены по ходу прогона: (1) отправка каждые 15 с вместо 30 с
    (`requestSend()` вызывался безусловно в `objectReadTask`); (2) двойное
    квотирование строк в override-payload (`""override""` вместо `"override"`).
    После исправлений перепрошито (`EXIT=0`) и проверено повторно.
  - Финальный полный деплой `25.10.2026.18.37` выполнен 2026-10-25 (frontend build,
    `upload`, `buildfs`, `uploadfs`, `EXIT=0`); после перезагрузки smoke-тест
    `PASS=30 FAIL=0`, `/config/version.json` отдаёт `25.10.2026.18.37`, артефакты
    в `bin/10-2026/25-10-2026/` переименованы.


## 2. Что осталось

- Заполнить описание репозитория и topics на GitHub.
- Проверить поведение UI при частичном сохранении и ошибках сети.
- Устранить UI-риски: общий успех «Сохранить все»; hamburger без обработчика.
- Рассмотреть аутентификацию API и маскирование секретов в ответах конфига.
- Поддерживать документацию и Memory Bank в актуальном состоянии.
- Рассмотреть добавление примеров новых типов объектов.
- Политику версионирования закрепить и автоматизировать (правила описаны в `README.md`
  и `docs/development.md` §11).

- Остаточные пункты после аудита 2026-11-03: удалить остальные профили браузеров в
  `tmp/verify/live/` (`chrome-prof`, `edge-prof`, `edge-prof-1905`); при желании —
  описать патчи в `include/` (или заменить заглушку `include/README`).

## 3. Известные проблемы

- `SystemAPI` не поддерживает `section=objects`; объекты меняются через `ObjectsAPI`.
- `apSsid` не применяется через `POST /api/config?section=wifi`.
- API без аутентификации; `GET /api/config?section=wifi` отдаёт `password` и `apPassword`
  в открытом виде. Скрипт smoke-теста маскирует секреты в логах.
- В комментариях `ObjectsAPI.hpp` упомянуты нереализованные маршруты `tasks`, `program`,
  `state`, `preset`.
- Нет автоматических тестов.
- Глобальная кнопка «Сохранить все» показывает общий успех даже при сбое отдельной секции (риск по коду).
- Мобильное меню (hamburger) скрыто CSS и не имеет обработчика; адаптивная вёрстка
  минимальна — есть `@media (max-width: 768px)` для меню.
- Реализован только HTTP-транспорт телеметрии.
- HTTP-транспорт телеметрии синхронный и блокирующий.
- Код LoRa/LoRaWAN не реализован: заданы только build-флаги региона EU868.

## 4. Решённые проблемы

| Дата | Проблема | Решение |
|---|---|---|
| 2026-10-24 | Схема `data/config/objects.json` не соответствовала ожиданиям кода | Приведена к структуре `id/name/type/variable/enabled/config` |
| 2026-10-24 | Отсутствовала инициализация `gPayloadMutex` | Мьютекс создаётся в `src/main.cpp` до запуска задач |
| 2026-10-24 | Отраслевые упоминания в документации | Удалены; шаблон описан как универсальный продукт |
| 2026-10-24 | Отраслевые примеры в комментариях `AbstractDeviceObject` | Заменены нейтральными (`temperature`, `humidity`, `relay1`) |
| 2026-10-24 | Плата не была в LAN, smoke-тест не запускался | Wi-Fi настроен через API на 2.4-ГГц `SNR-CPE-94F7`; IP `192.168.1.139` |
| 2026-10-24 | Smoke-тест API не выполнялся | `PASS=29 FAIL=0`; скрипт маскирует секреты в логах |
| 2026-10-24 | `mock/clear` перехватывался префиксным обработчиком `mock` | Подмаршрут регистрируется первым; smoke-тест проверяет снятие мока (`PASS=30 FAIL=0`) |
| 2026-10-24 | Веб-интерфейс не сохранял настройки | `main.js` заполняет формы и сохраняет через `/api/config`; объекты — через `/api/nocode/objects` |
| 2026-10-25 | Кликовая проверка UI не проводилась | Выполнена через Chrome CDP: 12/12 PASS, ошибок нет; скриншот и одноразовый скрипт вне репозитория |
| 2026-10-25 | Имена модулей не совпадали с назначением (`DebugManager`, `HardwarePins`, `lib/Objects`, namespace `NoCodeAPI`) | Переименованы в `FlashDebug`, `BoardPins`, `DeviceObjects`, `ObjectsAPI`; контрольная сборка — `SUCCESS` |
| 2026-10-25 | В корне репозитория накопились 44 лога сборки и прошивки (~218 КБ) и `build.log.err` | Логи удалены; `include/PatchForADS1X15.txt` перенесён в `scripts/patches/`, ссылка в `docs/development.md` обновлена |
| 2026-10-25 | Конвейер данных не обновлял датчики по таймеру, не отправлял данные сразу после API-изменений, по-разному применял моки и не использовал режим подмены | `objectReadTask` вызывает `readAll()` и реагирует на `gObjectReadTrigger`; публикация вызывает `gWifiSendTrigger`; моки сведены в `resolveFloatLocked`/`resolveBoolLocked`; реализован `isOverridePayloadMode` с fallback; сборка `SUCCESS`, smoke `PASS=30 FAIL=0` |
| 2026-10-25 | Отправка шла каждые 15 с вместо 30 с: `requestSend()` вызывался безусловно на каждом цикле `objectReadTask` | Триггер отправки только при изменении payload или явном API-запросе; периодический темп оставлен за `httpTelemetryTask` (`wiFiTxIntervalMs`). Живая проверка: 1 отправка за 25 с |
| 2026-10-25 | Строковые значения в override-payload квотировались дважды (`""override""`) | `toJSONString()` распознаёт уже сериализованный JSON (`"`, `{`, `[`, числа, bool, null) и не оборачивает повторно. Живая проверка: `{"e2e_marker":"override","nested":{"a":1}}` |
| 2026-10-28 | `POST /api/system/restart` не доставлял `200` (таймаут ~12 с из-за блокирующего `delay(1000)`) | Перезагрузка вынесена в задачу FreeRTOS (`vTaskDelay(300 мс)`); ответ `200` за 24 мс, `uptime` сбрасывается |
| 2026-10-28 | Релиз `v1.1.0`: грязное дерево, отсутствие `LICENSE`, красный smoke-скрипт | `LICENSE` MIT, smoke-скрипт починен под PowerShell 5.1 (`PASS=35`), коммит `b5095e7`, тег `v1.1.0`, релизная сборка `SUCCESS` |
| 2026-11-03 | `platformio.ini` испорчен (`espressif32@7.0.1@7.0.1@7.0.1`) — `pio run` падал с `VCSBaseException`; 16 расхождений Memory Bank и `docs/` с кодом | Запинка платформы снята (`espressif32`), `lib_deps` — точные версии; исправлены F1–F18 (аудит `audit_2026-11-03.md`); `pio run` `SUCCESS` (61.05 с), `upload` по COM5 `SUCCESS` (34.78 с), smoke `PASS=35 FAIL=0` |

## 5. Milestones

- [x] Каркас прошивки и библиотеки.
- [x] Объектная модель и HTTP API.
- [x] Frontend и сборка ассетов.
- [x] Патчи библиотек и скрипты сборки.
- [x] Документация и Memory Bank.
- [x] Публикация репозитория на GitHub (ветка `main`, SSH).
- [x] Smoke-тест HTTP API на реальной плате.
- [x] Проверка полного сценария на реальной плате: UI, обновление прошивки и обновление файловой системы проверены 2026-10-25.
- [x] Стабилизация конвейера данных и живой E2E на устройстве: периодическая и мгновенная отправка, режим подмены ON/OFF, исправлены дефекты темпа и квотирования строк (2026-10-25).
- [x] Релиз шаблона `v1.1.0` (2026-10-28): коммит `b5095e7`, `main` и тег `v1.1.0`
  на `origin`, релизная сборка из чистого дерева `SUCCESS`, артефакты
  `bin/10-2026/28-10-2026/` соответствуют версии `28.10.2026.15.20`.
  Процедура релиза описана в `docs/development.md` §11.
- [x] Автоматический релиз на GitHub (2026-10-28): `.github/workflows/release.yml`
  по тегу `v*` собирает frontend + прошивку, извлекает секцию `CHANGELOG.md`
  и создаёт Release с вложениями `Device_FW_*`/`Device_FS_*`; есть ручной запуск
  `workflow_dispatch`. Для тега `v1.1.0` релиз запускается вручную из Actions.
- [ ] Описание репозитория и topics на GitHub (вручную, вне workflow) — требует проверки.

## 2026-10-25 — 25.10.2026.19.05: исправление «Загрузка...» во вкладке «Переменные»

- Причина: у клиентских запросов не было таймаута (зависшее соединение ESP32 оставляло
  таблицу в исходном состоянии), а статика SPA отдавалась с `Cache-Control: max-age=86400`,
  поэтому после прошивки браузер до суток мог использовать старый `bundle.js`.
- Исправлено: `fetchWithTimeout()` (`AbortController`, 10 с) в `frontend/src/api.js`,
  кнопка «Повторить» в `frontend/src/main.js`, `Cache-Control: no-cache` для `/`,
  `bundle.js`, `style.css` и fallback в `lib/HttpServer/src/HttpServer.cpp`.
- Деплой `25.10.2026.19.05`: `frontend build`, `buildfs`, `uploadfs`, `upload` — `EXIT=0`.
- Проверка: `/config/version.json` = `25.10.2026.19.05`; заголовки `no-cache` подтверждены;
  headless Edge рендерит `#variablesBody` со строкой `temp1`; smoke-тест API —
  `PASS=30 FAIL=0` (`tmp/verify/live/smoke_19_05.log`).


## 2026-10-25 — динамическая ротация OLED

- `OledManager::updateDisplay()` циклически показывает системную страницу и по одной
  переменной `ObjectManager` каждые 5 с (`PAGE_ROTATE_MS = 5000`).
- Метаданные страниц (`variable`, `name`, `unit`, `type`, `isBool`) кэшируются в
  `OledManager::_pages` и перестраиваются только при изменении
  `ObjectManager::structureVersion()`; значения читаются вживую каждый кадр через
  `getFloat()`/`getBool()`.
- В `ObjectManager` добавлены `ObjectVariableMeta`, потокобезопасный
  `getVariablesSnapshot()` и счётчик `_structureVersion`; `markStructureDirty()`
  инкрементирует версию.
- Проверка сборки: `pio run` — `SUCCESS` (16.30 с), RAM 14.1%, Flash 16.4%.
