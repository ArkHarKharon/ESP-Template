# Разработка и сборка

## 1. Требования

- PlatformIO Core 6.x.
- Node.js 18+ и npm.
- Python 3 (используется сборочными скриптами).
- Плата Heltec WiFi LoRa 32 V4, 16 MB flash, USB-кабель.

> На рабочей машине PlatformIO установлен в `%USERPROFILE%\.platformio\penv\Scripts\platformio.exe`
> и отсутствует в `PATH`. Команды ниже можно запускать по полному пути.

## 2. Порядок сборки

Frontend собирается **до** прошивки и файловой системы: ассеты попадают в `data/`,
а затем упаковываются в образ LittleFS.

### 2.1. Frontend

```bash
cd frontend
npm install
npm run build
```

- Vite собирает `bundle.js` и `style.css` в `data/`.
- Плагин `update-version` обновляет `data/config/version.json`.
- `emptyOutDir: false`, поэтому `data/config/*.json` не удаляются.

### 2.2. Прошивка

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run
```

### 2.3. Загрузка прошивки

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run --target upload
```

### 2.4. Файловая система

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run --target buildfs
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run --target uploadfs
```

### 2.5. Монитор порта

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" device monitor -b 115200
```

В `platformio.ini` заданы `monitor_dtr = 0` и `monitor_rts = 0`.

## 3. Скрипты и патчи

`extra_scripts` в `platformio.ini` автоматически запускает:

| Скрипт | Когда | Что делает |
|---|---|---|
| `scripts/apply_all_patches.py` | перед сборкой | Применяет патчи к сторонним библиотекам |
| `scripts/gzip_data.py` | перед `buildfs`/`uploadfs` | Сжимает `.html`, `.css`, `.js`, `.json` в `.gz` |
| `scripts/copy_bins.py` | после сборки/загрузки | Копирует бинарники в `bin/<MM-YYYY>/<DD-MM-YYYY>/` и переименовывает |

Патчи:

- `scripts/patches/PatchForADS1X15.txt`, `scripts/patches/patch_ads1x15.py` — исправления ADS1X15.
- `include/PatchForLoRaMAC.txt`, `scripts/patches/patch_region_eu868.py` — регион EU868.

Если патчи не применяются — удалите `.pio/libdeps` и пересоберите проект.

## 4. Версионирование и артефакты

- Версия шаблона фиксируется в `CHANGELOG.md` (текущая — `1.1.0`).
- Версия сборки формируется Vite при `npm run build` в формате `DD.MM.YYYY.HH.MM`
  и записывается в `data/config/version.json`.
- `scripts/copy_bins.py` складывает артефакты в `bin/<MM-YYYY>/<DD-MM-YYYY>/`:
  - `firmware.bin` → `Device_FW_<version>.bin`;
  - `littlefs.bin` → `Device_FS_<version>.bin`;
  - также копируются `bootloader.bin` и `partitions.bin`.
- Каталог `bin/` в git не попадает.

## 5. Git и структура репозитория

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
├── docs/
├── memory-bank/
└── frontend/
```

`.gitignore` исключает:

- `.pio`, `bin`, `*.log`, `*.log.*`;
- `frontend/node_modules`, `frontend/package-lock.json`;
- сгенерированные ассеты `data/*`, кроме `data/config/*.json` и без `*.gz`;
- `scripts/patches/__pycache__`.

## 6. Чеклист нового проекта

- [ ] Скопировать шаблон в новую папку без `.git` и выполнить `git init`.
- [ ] Переименовать папку проекта и обновить название в `README.md`.
- [ ] Изменить `name` в `frontend/package.json`, `<title>` и логотип в `frontend/index.html`.
- [ ] Изменить значения по умолчанию в `lib/AppConfig/include/AppConfig.hpp`:
  `deviceName` (`GenericDevice`) и `apSsid` (`Device-AP`).
- [ ] Обновить `CHANGELOG.md` под новую версию.
- [ ] Проверить пины в `lib/BoardPins/include/BoardPins.hpp`.
- [ ] Обновить `data/config/objects.json` под свои объекты.
- [ ] Собрать frontend и прошить прошивку + ФС.
- [ ] Проверить старт AP и веб-интерфейс.

## 7. Проверка после прошивки

1. В Serial должно появиться `Setup OK` и строка со свободной кучей.
2. Устройство поднимает AP `Device-AP` (по умолчанию) с адресом `192.168.4.1`.
3. `GET /api/system/status` возвращает JSON со статусом.
4. Веб-интерфейс открывается по `http://192.168.4.1/`.
5. `GET /api/nocode/objects` возвращает объекты из `objects.json`.

## 8. Полезные команды

```powershell
# Полная очистка сборки
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run --target clean

# Стереть flash (удалит NVS и LittleFS)
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run --target erase
```

## 9. Диагностика

Типовые проблемы и решения — в [troubleshooting.md](troubleshooting.md).
