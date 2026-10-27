# Tech Context

## 1. Технологический стек

| Уровень | Технологии |
|---|---|
| Прошивка | C++17, Arduino framework, FreeRTOS |
| Сборка | PlatformIO |
| Целевая плата | Heltec WiFi LoRa 32 V4 (ESP32-S3, 16 MB flash, SX1262) |
| Файловая система | LittleFS |
| Конфигурация | NVS (Preferences), JSON |
| HTTP | ESPAsyncWebServer, AsyncTCP |
| OLED | SSD1306, U8g2 |
| Frontend | Vanilla JS (ES-модули), Vite |
| Скрипты | Python 3, Node.js / npm, Git |

## 2. Конфигурация сборки (`platformio.ini`)

- Платформа `espressif32`, плата `heltec_wifi_lora_32_V4`.
- Flash 16 MB, LittleFS, CPU 240 MHz, `-O2`.
- C++17, лимит вложенности ArduinoJson — 20.
- `lib_ldf_mode = deep+`, `lib_archive = no`.
- `extra_scripts`: `scripts/apply_all_patches.py`, `scripts/gzip_data.py`,
  `scripts/copy_bins.py`.
- Пользовательские `build_flags` и патчи библиотек — в `include/`.

## 3. Ключевые зависимости (`lib_deps`)

- `bblanchon/ArduinoJson@^7.4.2`
- `ESP32Async/AsyncTCP@^3.4.9`
- `ESP32Async/ESPAsyncWebServer@^3.9.5`
- `olikraus/U8g2@^2.36.16`
- `jgromes/RadioLib@^7.6.0`
- `knolleary/PubSubClient@^2.8`

Точные версии — в `platformio.ini`. Зависимости устанавливаются PlatformIO автоматически.

## 4. Патчи сторонних библиотек

- Патчи хранятся в `include/` и применяются скриптом `scripts/apply_all_patches.py`
  до компиляции. Скрипт идемпотентен и пропускает уже применённые патчи.
- Утилита `scripts/patches/patch_ads1x15.py` позволяет применять/откатывать патч вручную
  (`--list`, `--dry-run`, `--revert`).
- Подробности — в `include/README.md`.

## 5. Артефакты сборки

- Прошивка: `.pio/build/heltec_wifi_lora_32_V4/firmware.bin`.
- Файловая система: `.pio/build/heltec_wifi_lora_32_V4/littlefs.bin`.
- Версия берётся из `data/config/version.json`; скрипт `copy_bins.py` складывает
  артефакты в `bin/<MM-YYYY>/<DD-MM-YYYY>/` и переименовывает их в `Device_FW_<version>.bin`
  и `Device_FS_<version>.bin`.

## 6. Frontend

- Исходный код: `frontend/src/`, сборка Vite → `data/`.
- Ассеты сжимаются в `.gz` скриптом `gzip_data.py` после `npm run build`.
- Вкладки: Общее, Wi-Fi, Задержки, Интеграции, Объекты, Переменные.
- API-вызовы через `frontend/src/config.js` (маршруты) и `frontend/src/api.js`
  (`fetchWithTimeout`, обёртки над `fetch`).

## 7. Ограничения

- Команды оболочки в рабочей среде принудительно прерываются примерно через 30 с.
  Длительные операции (`run --target upload`, `uploadfs`, `erase`, полная сборка)
  нужно запускать в фоне с записью в лог и опросом статуса; это ограничение
  инструмента, а не дефект проекта. Пример: `upload` был прерван на 73 %, при
  повторном фоновом запуске завершился успешно за 34 с.
- Автоматических тестов в репозитории нет.
- Секреты и реальные конфигурации в репозиторий не попадают.
- Патчи применяются только при сборке через PlatformIO; ручная сборка без `extra_scripts`
  не поддерживается.
- Реализован только HTTP-транспорт телеметрии.

## 8. Версии

- PlatformIO Core — актуальная версия в окружении разработчика.
- Версия прошивки и frontend фиксируется в `data/config/version.json`
  и отображается в веб-интерфейсе.
