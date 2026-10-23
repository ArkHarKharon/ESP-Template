# Модуль RTOSManager

## Назначение

**RTOSManager** — центральный менеджер FreeRTOS задач для ESP32. Обеспечивает создание, остановку, перезапуск, приостановку и возобновление системных задач. Упрощает распределение задач по ядрам (CPU cores) и управление их жизненным циклом.

Все основные фоновые процессы (опрос датчиков, отправка телеметрии, работа с дисплеем, LoRa, LoRaWAN, Telegram, сетевой мониторинг и т.д.) запускаются через этот менеджер.

---

## Основные составляющие

### Класс `RTOSManager` (синглтон, экземпляр `rtosManager`)

**Методы управления задачами:**

| Метод | Описание |
|-------|----------|
| `addTask(name, fn, stack, params, priority, core)` | Создаёт задачу и привязывает её к указанному ядру. |
| `stopTask(name)` | Удаляет задачу по имени. |
| `restartTask(name, fn, stack, params, priority, core)` | Останавливает и заново создаёт задачу. |
| `hasTask(name)` | Проверяет, существует ли задача с таким именем. |
| `suspendAllTasksExcept(taskToKeep)` | Приостанавливает все задачи, кроме указанной (сохраняет список для последующего возобновления). |
| `resumeAllTasks()` | Возобновляет все ранее приостановленные задачи. |

---

### Статические функции задач (определены в `RTOSManager.cpp`)

| Задача | Ядро | Назначение |
|--------|------|------------|
| `objectReadTask` | 1 | Опрос датчиков (`ObjectManager::readAll()`), обновление `gSharedPayload`, контроль кучи. |
| `oledTask` | 1 | Обновление OLED-дисплея (по кнопке — показ статуса, иначе — циклический показ переменных). |
| `loRaTask` | 1 | Периодическая отправка данных по LoRa peer‑to‑peer + приём (RX окно 2 с). |
| `cBoxSendTask` | 1 | Отправка данных по протоколу CBox (через LoRa) с интервалом из конфига. |
| `loRaWANTask` | 1 | Цикл LoRaWAN стека (`LoRaWAN_Loop()`). |
| `heltecLicenseTask` | 1 | Однократная проверка и запись лицензионного ключа во Flash, запуск `Mcu.begin()`. |
| `stepperTickTask` | 1 | Вызов `ObjectManager::tickAll()` каждую миллисекунду для обслуживания шаговых двигателей. |
| `tbTask` | 0 | Цикл ThingsBoard клиента (RPC + OTA). |
| `httpTelemetryTask` | 0 | Отправка телеметрии по HTTP (по триггеру или по интервалу). |
| `mqttTelemetryTask` | 0 | Отправка телеметрии по MQTT (аналогично). |
| `netCheckTask` | 0 | Мониторинг Wi‑Fi и переподключение при обрыве (каждые 30 с). |
| `telegramTask` | 0 | Обработка команд Telegram и отправка уведомлений. |

---

## Взаимодействие с другими модулями

- **ObjectManager** – используется в `objectReadTask`, `stepperTickTask`, `oledTask`.
- **DevicePayload** – обновляется в `objectReadTask`, используется в задачах отправки.
- **WiFiManager** – вызывается в `netCheckTask`.
- **HttpTransport / MqttTransport / CBoxTransport** – отправка данных.
- **LoRaManager / LoRaWAN** – работа с радиомодулями.
- **OledManager** – отображение информации.
- **TelegramManager** – обработка команд.
- **AppConfig** – чтение интервалов и флагов.
- **ThingsBoardClient** – RPC и OTA.

---

## Зависимости

- FreeRTOS (`freertos/FreeRTOS.h`, `freertos/task.h`)
- Arduino-ядро ESP32
- Модули проекта: ObjectManager, DevicePayload, WiFiManager, HTTPTransport, MqttTransport, CBoxTransport, LoRaManager, LoRaWAN_Loop, OledManager, TelegramManager, AppConfig, ThingsBoardClient, LicenseManager.

---

## Особенности

- Все задачи создаются с привязкой к конкретному ядру (core 0 – сетевые, core 1 – логика/железо).
- Предусмотрен механизм приостановки всех задач, кроме одной (используется, например, при OTA-обновлении).
- Задача `heltecLicenseTask` выполняется однократно и завершает себя после записи лицензии или активации.
- Глобальный флаг `goingToSleep` позволяет задачам переходить в бесконечное ожидание перед переходом в сон.
- В `objectReadTask` реализован watchdog по свободной куче (при падении ниже 40 КБ происходит перезагрузка).
