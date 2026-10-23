# Модуль HttpServer

## Назначение

**HttpServer** — это обёртка над `ESPAsyncWebServer`, предоставляющая единую точку управления HTTP-сервером на порту 80. Основные задачи:

- Раздача статических файлов SPA (Single Page Application) из LittleFS (папка `/data`).
- Регистрация всех API-эндпоинтов, определённых в других модулях (SystemAPI, NoCodeAPI, TransportAPI, FridgeAPI, TestingAPI, PresetsAPI).
- Обработка SPA-маршрутизации (fallback на `index.html` для всех не-API запросов).

---

## Основные составляющие

### Класс `HttpServer` (синглтон)

```cpp
class HttpServer {
public:
    static HttpServer& instance();
    void begin();                       // Запуск сервера (регистрация роутов и старт)
    AsyncWebServer& server();           // Доступ к объекту сервера для регистрации
private:
    void setupStaticFiles();            // Настройка раздачи статики
    void setupFallback();               // SPA fallback
};
```

---

## Методы

### `begin()`
- Регистрирует все API-роуты через вызовы `*API::registerRoutes(server())`.
- Настраивает раздачу статических файлов (поддержка сжатых `.gz` версий).
- Устанавливает fallback для SPA (все GET-запросы, не начинающиеся с `/api/`, отдают `index.html`).
- Запускает сервер.

### `server()`
- Возвращает ссылку на `AsyncWebServer&` для ручной регистрации дополнительных роутов (если требуется).

---

## Взаимодействие с другими модулями

- **SystemAPI, NoCodeAPI, TransportAPI, FridgeAPI, TestingAPI, PresetsAPI** – все эти модули регистрируют свои эндпоинты через `HttpServer::instance().server()`.
- **LittleFS** – используется для хранения статических файлов веб-интерфейса.
- **WiFi** – сервер запускается после установки соединения (или в режиме AP).

---

## Особенности

- Статические файлы отдаются с кэшированием на 1 день (`max-age=86400`).
- Поддерживаются сжатые `.gz` версии файлов (автоматически добавляется заголовок `Content-Encoding: gzip`).
- Все запросы, не попадающие в API, направляются на `index.html` (для корректной работы React-роутинга).

---

## Зависимости

- `ESPAsyncWebServer`
- `LittleFS`
- Все API-модули (SystemAPI, ObjectsAPI, TransportAPI, FridgeAPI, TestingAPI, PresetsAPI)

---

## Примечания

- Сервер запускается однократно вызовом `HttpServer::instance().begin()` после инициализации файловой системы и сети.
- Если файлы фронтенда не собраны, сервер возвращает простую текстовую заглушку на корневом пути.
- Для добавления новых API достаточно зарегистрировать их в `begin()` через соответствующий вызов `registerRoutes`.
