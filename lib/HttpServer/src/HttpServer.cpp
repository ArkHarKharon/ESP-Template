#include "HttpServer.hpp"
#include "SystemAPI.hpp"
#include "ObjectsAPI.hpp"
#include "TransportAPI.hpp"
#include "TestingAPI.hpp"

HttpServer& HttpServer::instance() {
    static HttpServer inst;
    return inst;
}

void HttpServer::begin() {
    if (_started) return;

    // Регистрируем API роуты (порядок важен — более специфичные раньше)
    SystemAPI::registerRoutes(_server);
    NoCodeAPI::registerRoutes(_server);
    TransportAPI::registerRoutes(_server);
    TestingAPI::registerRoutes(_server);


    // Статика SPA (Vite build → data/)
    setupStaticFiles();

    // SPA fallback: всё что не /api/* → index.html
    setupFallback();

    _server.begin();
    _started = true;
    Serial.println("[HttpServer] Запущен на порту 80");
}

void HttpServer::setupStaticFiles() {
    // Gzip-сжатые файлы (если есть .gz версия — отдаём её)
    _server.serveStatic("/", LittleFS, "/").setCacheControl("max-age=86400");

    // Явные маршруты для index
    _server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
        if (LittleFS.exists("/index.html.gz")) {
            AsyncWebServerResponse* r = req->beginResponse(LittleFS, "/index.html.gz", "text/html");
            r->addHeader("Content-Encoding", "gzip");
            req->send(r);
        } else if (LittleFS.exists("/index.html")) {
            req->send(LittleFS, "/index.html", "text/html");
        } else {
            req->send(200, "text/plain", "Device Template - No frontend built yet");
        }
    });
}

void HttpServer::setupFallback() {
    // SPA: любой GET не на /api/ → index.html (react-router поддержка)
    _server.onNotFound([](AsyncWebServerRequest* req) {
        if (req->method() != HTTP_GET) {
            req->send(404, "application/json", R"({"status":"error","msg":"not found"})");
            return;
        }
        if (req->url().startsWith("/api/")) {
            req->send(404, "application/json", R"({"status":"error","msg":"api route not found"})");
            return;
        }
        if (LittleFS.exists("/index.html.gz")) {
            AsyncWebServerResponse* r = req->beginResponse(LittleFS, "/index.html.gz", "text/html");
            r->addHeader("Content-Encoding", "gzip");
            req->send(r);
        } else if (LittleFS.exists("/index.html")) {
            req->send(LittleFS, "/index.html", "text/html");
        } else {
            req->send(404, "text/plain", "Not found");
        }
    });
}
