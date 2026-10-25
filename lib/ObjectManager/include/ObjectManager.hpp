#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <memory>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <map>
#include "AbstractDeviceObject.hpp"
#include "ObjectRegistry.hpp"
#include "DevicePayload.hpp"

static constexpr const char* OM_FILE = "/config/objects.json";

// ================================================================== //
//  ObjectManager — синглтон, владелец всех объектов устройства       //
//                                                                    //
//  _objects: vector<unique_ptr<AbstractDeviceObject>>                //
//  unique_ptr — нулевой overhead, удаляет объект автоматически       //
//  при erase() или clear(). Нет ручного delete, нет утечек.          //
// ================================================================== //
class ObjectManager {
public:
    static ObjectManager& instance();

    bool   loadFromLittleFS(const char* path = OM_FILE);
    bool   saveToLittleFS  (const char* path = OM_FILE);
    bool   loadFromJSON    (const String& json);
    String toJSON          () const;

    bool initAll();
    void readAll();
    void tickAll();

    // Mocking
    void setMock(const String& variable, const String& value);
    void clearMock(const String& variable);
    bool isMocked(const String& variable) const;

    float  getFloat  (const String& var, float def = NAN)  const;
    bool   getBool   (const String& var, bool  def = false) const;
    bool   isValid   (const String& var) const;
    bool   hasVariable(const String& var) const;

    bool   setRelay      (const String& var, bool  state);
    bool   setGlobalFloat(const String& var, float val);
    bool   setGlobalBool (const String& var, bool  val);

    bool   addObject   (const String& objectJSON);
    bool   removeObject(const String& id);
    bool   replaceAll  (const String& jsonArray);
    AbstractDeviceObject* getObject(const String& variable) const;

    // Полный rebuild (первый запуск / изменение набора объектов)
    void toPayload    (DevicePayload& payload) const;

    // Горячий путь: обновляет только VALUES, ключи не трогает
    // → нет alloc/dealloc String ключей каждые 500 мс
    void updatePayload(DevicePayload& payload) const;

    // includeDisabled=false — только активные объекты (для телеметрии/снимка).
    // includeDisabled=true  — все объекты, включая выключенные (для UI-управления).
    String getVariablesJSON(bool includeDisabled = false) const;
    size_t countEnabled()     const;

    // unique_ptr: объект жив пока ObjectManager жив
    const std::vector<std::unique_ptr<AbstractDeviceObject>>& objects() const { return _objects; }

private:
    ObjectManager();
    ~ObjectManager();  // unique_ptr освобождает объекты сам
    ObjectManager(const ObjectManager&)            = delete;
    ObjectManager& operator=(const ObjectManager&) = delete;

    // unique_ptr — явное владение, нет ручного delete
    std::vector<std::unique_ptr<AbstractDeviceObject>> _objects;

    // Хранилище подмененых переменных
    std::map<String, String> _mocks; 

    std::map<String, float> _floatValues;
    std::map<String, bool>  _boolValues;
    std::map<String, bool>  _validFlags;

    String _rawJSON;
    SemaphoreHandle_t _mutex = nullptr;

    void rebuildFromParsed(JsonArrayConst arr);
    void flushValuesToCache();

    bool lock  (TickType_t timeout = portMAX_DELAY) const {
        return xSemaphoreTake(_mutex, timeout) == pdTRUE;
    }
    void unlock() const { xSemaphoreGive(_mutex); }
};