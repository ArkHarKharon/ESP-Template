#include "RTOSManager.hpp"
#include "ObjectManager.hpp"
#include "DevicePayload.hpp"
#include "HttpTransport.hpp"
#include "WiFiManager.hpp"
#include "OledManager.hpp"
#include "AppConfig.hpp"
#include "HardwarePins.hpp"

RTOSManager rtosManager;

void RTOSManager::addTask(const char* name,
                          TaskFunction_t fn,
                          uint32_t stackSize,
                          void* params,
                          UBaseType_t priority,
                          BaseType_t core) {
    TaskHandle_t handle = nullptr;
    xTaskCreatePinnedToCore(fn, name, stackSize, params, priority, &handle, core);
    _tasks[name] = handle;
}

void RTOSManager::stopTask(const char* name) {
    auto it = _tasks.find(name);
    if (it != _tasks.end() && it->second != nullptr) {
        vTaskDelete(it->second);
        _tasks.erase(it);
    }
}

void RTOSManager::restartTask(const char* name,
                              TaskFunction_t fn,
                              uint32_t stackSize,
                              void* params,
                              UBaseType_t priority,
                              BaseType_t core) {
    stopTask(name);
    addTask(name, fn, stackSize, params, priority, core);
}

bool RTOSManager::hasTask(const char* name) const {
    return _tasks.find(name) != _tasks.end();
}

void RTOSManager::suspendAllTasksExcept(const char* taskToKeep) {
    _suspendedTasks.clear();
    for (auto& [name, handle] : _tasks) {
        if (name != taskToKeep && handle != nullptr) {
            vTaskSuspend(handle);
            _suspendedTasks.push_back(handle);
        }
    }
}

void RTOSManager::resumeAllTasks() {
    for (auto handle : _suspendedTasks) {
        if (handle != nullptr) {
            vTaskResume(handle);
        }
    }
    _suspendedTasks.clear();
}

// ================================================================== //
//  objectReadTask  (core 1)                                          //
// ================================================================== //
void RTOSManager::objectReadTask(void* pvParams) {
    static size_t lastObjectCount = 0;
    for (;;) {
        if (goingToSleep) { vTaskDelay(portMAX_DELAY); }

        DevicePayload snap;
        auto& om = ObjectManager::instance();
        const size_t currentCount = om.countEnabled();
        if (currentCount != lastObjectCount) {
            snap.clear();
            om.toPayload(snap);
            lastObjectCount = currentCount;
        } else {
            om.updatePayload(snap);
        }

        if (xSemaphoreTake(gPayloadMutex, pdMS_TO_TICKS(20)) == pdTRUE) {
            gSharedPayload = snap;
            xSemaphoreGive(gPayloadMutex);
        }

        if (ESP.getFreeHeap() < 20000) {
            Serial.printf("[WATCHDOG] Heap %u bytes — restarting\n", ESP.getFreeHeap());
            vTaskDelay(pdMS_TO_TICKS(500));
            ESP.restart();
        }

        vTaskDelay(pdMS_TO_TICKS(AppConfig::instance().timeouts.objectsReadTimeoutMs));
    }
}

// ================================================================== //
//  httpTelemetryTask  (core 0)                                       //
// ================================================================== //
void RTOSManager::httpTelemetryTask(void* pvParams) {
    vTaskDelay(pdMS_TO_TICKS(AppConfig::instance().timeouts.objectsReadTimeoutMs));
    const uint32_t intervalMs = AppConfig::instance().timeouts.wiFiTxIntervalMs;
    for (;;) {
        if (goingToSleep) { vTaskDelay(portMAX_DELAY); }

        if (gWifiSendTrigger) {
            xSemaphoreTake(gWifiSendTrigger, pdMS_TO_TICKS(intervalMs));
        } else {
            vTaskDelay(pdMS_TO_TICKS(intervalMs));
        }

        static DevicePayload snapshot;
        snapshot.clear();
        if (xSemaphoreTake(gPayloadMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            snapshot = gSharedPayload;
            xSemaphoreGive(gPayloadMutex);
        }

        if (snapshot.size() == 0) continue;

        Serial.println("[DevicePayload] HTTP send: " + snapshot.toJSONString());
        HttpTransport::instance().send(snapshot);
    }
}

// ================================================================== //
//  netCheckTask  (core 0)                                            //
// ================================================================== //
void RTOSManager::netCheckTask(void* pvParams) {
    for (;;) {
        if (goingToSleep) { vTaskDelay(portMAX_DELAY); }
        WiFiManager::instance().checkAndReconnect();
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}

// ================================================================== //
//  oledTask  (core 1)                                                //
// ================================================================== //
void RTOSManager::oledTask(void* pvParams) {
    for (;;) {
        if (goingToSleep) { vTaskDelay(portMAX_DELAY); }

        if (digitalRead(BOOT_KEY) == LOW) {
            if (WiFi.status() == WL_CONNECTED) {
                OledManager::instance().displayIpOnPrgButton(WiFi.localIP().toString(), WiFi.SSID());
            } else {
                OledManager::instance().displayWiFiAPOnPrgButton(
                    AppConfig::instance().wifi.apSsid,
                    AppConfig::instance().wifi.apPassword,
                    WiFi.softAPIP().toString());
            }
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }

        OledManager::instance().updateDisplay();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
