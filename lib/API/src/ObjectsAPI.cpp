#include "ObjectsAPI.hpp"
#include "ObjectManager.hpp"
#include "ObjectRegistry.hpp"
#include <ArduinoJson.h>
#include <LittleFS.h>

static bool ncAccum(AsyncWebServerRequest* req,
                     uint8_t* data, size_t len,
                     size_t index, size_t total, String& out) {
    if (index == 0) {
        char* buf = (char*)malloc(total + 1);
        if (!buf) { req->send(500, "application/json",
                              R"({"status":"error","msg":"oom"})"); return false; }
        req->_tempObject = buf;
    }
    if (!req->_tempObject) return false;
    char* buf = (char*)req->_tempObject;
    memcpy(buf + index, data, len);
    if (index + len >= total) {
        buf[total] = '\0'; out = String(buf);
        free(req->_tempObject); req->_tempObject = nullptr;
        return true;
    }
    return false;
}

void NoCodeAPI::registerRoutes(AsyncWebServer& server) {

    // Подмаршруты регистрируются ДО префикса "/api/nocode/objects":
    // canHandle() совпадает по префиксу, иначе GET-префикс перехватит их.

    // ---- POST /api/nocode/objects/add ---------------------------
    server.on("/api/nocode/objects/add", HTTP_POST,
        [](AsyncWebServerRequest*) {}, nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len,
           size_t index, size_t total) {
            String body;
            if (!ncAccum(req, data, len, index, total, body)) return;
            JsonDocument doc;
            if (deserializeJson(doc, body) != DeserializationError::Ok ||
                !doc.is<JsonObject>() ||
                !doc["id"].is<const char*>() ||
                !doc["type"].is<const char*>() ||
                !doc["variable"].is<const char*>()) {
                req->send(400, "application/json",
                          R"({"status":"error","msg":"id, type and variable required"})");
                return;
            }
            bool ok = ObjectManager::instance().addObject(body);
            req->send(ok ? 200 : 409, "application/json",
                ok ? R"({"status":"ok","msg":"Object added"})"
                   : R"({"status":"error","msg":"addObject failed - duplicate id/variable, unknown type or invalid config"})");
        });


    // ---- POST /api/nocode/objects/delete ------------------------
    server.on("/api/nocode/objects/delete", HTTP_POST,
        [](AsyncWebServerRequest*) {}, nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len,
           size_t index, size_t total) {
            String body;
            if (!ncAccum(req, data, len, index, total, body)) return;
            JsonDocument doc;
            if (deserializeJson(doc, body) != DeserializationError::Ok ||
                !doc["id"].is<const char*>()) {
                req->send(400, "application/json",
                          R"({"status":"error","msg":"id required"})");
                return;
            }
            bool ok = ObjectManager::instance().removeObject(doc["id"].as<String>());
            req->send(ok ? 200 : 404, "application/json",
                ok ? R"({"status":"ok"})"
                   : R"({"status":"error","msg":"not found"})");
        });


    // Замена всех объектов (полная перезапись)
    server.on("/api/nocode/objects/replace", HTTP_POST,
        [](AsyncWebServerRequest*) {}, nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len,
        size_t index, size_t total) {
            String body;
            if (!ncAccum(req, data, len, index, total, body)) return;

            bool ok = ObjectManager::instance().replaceAll(body);

            req->send(ok ? 200 : 400, "application/json",
                ok ? R"({"status":"ok","msg":"Objects replaced"})"
                : R"({"status":"error","msg":"replaceAll failed - invalid JSON or object creation error"})");
        });


    // ---- GET /api/nocode/objects --------------------------------
    server.on("/api/nocode/objects", HTTP_GET,
        [](AsyncWebServerRequest* req) {
            req->send(200, "application/json",
                      ObjectManager::instance().toJSON());
        });


    // ---- GET /api/nocode/variables ------------------------------
    server.on("/api/nocode/variables", HTTP_GET,
        [](AsyncWebServerRequest* req) {
            const bool all = req->hasParam("all");
            req->send(200, "application/json",
                      ObjectManager::instance().getVariablesJSON(all));
        });

    // ---- POST /api/nocode/variables/set -------------------------
    server.on("/api/nocode/variables/set", HTTP_POST,
        [](AsyncWebServerRequest*) {}, nullptr,
        [](AsyncWebServerRequest* req, uint8_t* data, size_t len,
           size_t index, size_t total) {
            String body;
            if (!ncAccum(req, data, len, index, total, body)) return;
            JsonDocument doc;
            if (deserializeJson(doc, body) != DeserializationError::Ok ||
                !doc["variable"].is<const char*>()) {
                req->send(400, "application/json",
                          R"({"status":"error","msg":"variable required"})");
                return;
            }
            String var = doc["variable"].as<String>();
            bool ok = false;
            if (doc["value"].is<bool>())
                ok = ObjectManager::instance().setGlobalBool(var, doc["value"].as<bool>());
            else if (doc["value"].is<float>() || doc["value"].is<int>())
                ok = ObjectManager::instance().setGlobalFloat(var, doc["value"].as<float>());
            req->send(ok ? 200 : 404, "application/json",
                ok ? R"({"status":"ok"})"
                   : R"({"status":"error","msg":"variable not found"})");
        });

    // ---- GET /api/nocode/object-types ---------------------------
    server.on("/api/nocode/object-types", HTTP_GET,
        [](AsyncWebServerRequest* req) {
            JsonDocument doc;
            JsonArray arr = doc.to<JsonArray>();
            for (const auto& t : ObjectRegistry::instance().registeredTypes())
                arr.add(t);
            String out; serializeJson(doc, out);
            req->send(200, "application/json", out);
        });

}
