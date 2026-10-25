#include "DevicePayload.hpp"
#include "ObjectManager.hpp"
#include <memory>

// ================================================================== //
//  Singleton                                                          //
// ================================================================== //

void ObjectManager::toPayload(DevicePayload& payload) const {
    if (!lock(pdMS_TO_TICKS(50))) return;
    for (const auto& kv : _floatValues)
        if (!isnan(kv.second)) payload.add(kv.first, kv.second);
    for (const auto& kv : _boolValues)
        payload.add(kv.first, kv.second);
    unlock();
}

void ObjectManager::updatePayload(DevicePayload& payload) const {
    // Горячий путь: обновляет значения на месте без alloc/dealloc ключей.
    if (!lock(pdMS_TO_TICKS(50))) return;

    // 1. Обновляем float-переменные
    for (const auto& kv : _floatValues) {
        const String& var = kv.first;
        float val = kv.second;

        // Прямая проверка мока внутри удерживаемого мьютекса
        auto mockIt = _mocks.find(var);
        if (mockIt != _mocks.end()) {
            val = mockIt->second.toFloat();
        }

        // Записываем в payload, если итоговое значение (реальное или мок) не NaN
        if (!isnan(val)) {
            payload.update(var, val);
        }
    }

    // 2. Обновляем bool-переменные
    for (const auto& kv : _boolValues) {
        const String& var = kv.first;
        bool val = kv.second;

        auto mockIt = _mocks.find(var);
        if (mockIt != _mocks.end()) {
            val = (mockIt->second == "true" || mockIt->second == "1");
        }

        payload.update(var, val);
    }

    unlock();
}

size_t ObjectManager::countEnabled() const {
    size_t n = 0;
    for (const auto& obj : _objects) if (obj->enabled()) n++;
    return n;
}


ObjectManager& ObjectManager::instance() {
    static ObjectManager inst;
    return inst;
}

ObjectManager::ObjectManager() {
    _mutex = xSemaphoreCreateMutex();
    configASSERT(_mutex);
}

ObjectManager::~ObjectManager() {
    // unique_ptr в _objects автоматически удаляет объекты при разрушении вектора
    if (_mutex) vSemaphoreDelete(_mutex);
}

// ================================================================== //
//  Загрузка / сохранение                                             //
// ================================================================== //
bool ObjectManager::loadFromLittleFS(const char* path) {
    if (!LittleFS.exists(path)) {
        Serial.printf("[ObjectManager] %s не найден\n", path);
        return true;  // не ошибка — просто пусто
    }
    File f = LittleFS.open(path, "r");
    if (!f) return false;
    String json = f.readString();
    f.close();
    return loadFromJSON(json);
}

bool ObjectManager::saveToLittleFS(const char* path) {
    File f = LittleFS.open(path, "w");
    if (!f) return false;
    f.print(_rawJSON);
    f.close();
    Serial.printf("[ObjectManager] Сохранено → %s (%u байт)\n",
                  path, _rawJSON.length());
    return true;
}

bool ObjectManager::loadFromJSON(const String& json) {
    JsonDocument doc;
    auto err = deserializeJson(doc, json);
    if (err != DeserializationError::Ok || !doc.is<JsonArray>()) {
        Serial.printf("[ObjectManager] Ошибка парсинга: %s\n", err.c_str());
        return false;
    }
    _rawJSON = json;
    Serial.printf("[ObjectManager] JSON загружен (%u байт)\n", json.length());
    return true;
}

String ObjectManager::toJSON() const {
    // Пересериализуем из живых объектов (может отличаться после writeFloat)
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const auto& obj : _objects)
        obj->toJSON(arr.add<JsonObject>());
    String out;
    serializeJson(doc, out);
    return out;
}

// ================================================================== //
//  initAll                                                           //
// ================================================================== //
bool ObjectManager::initAll() {
    Serial.println("[ObjectManager] initAll...");

    // 1. Снимаем snapshot текущих значений (hot-reload: сохранить состояния)
    std::map<String, float> savedFloats;
    std::map<String, bool>  savedBools;
    if (lock(pdMS_TO_TICKS(100))) {
        savedFloats = _floatValues;
        savedBools  = _boolValues;
        unlock();
    }

    // 2. Пересоздаём объекты из хранимого JSON
    _objects.clear();

    // Сбрасываем кэш: после rebuild набор ключей может измениться.
    // Следующий flushValuesToCache() создаст ключи заново (1 alloc на ключ).
    if (lock(pdMS_TO_TICKS(50))) {
        _floatValues.clear();
        _boolValues.clear();
        _validFlags.clear();
        unlock();
    }

    if (!_rawJSON.isEmpty()) {
        JsonDocument doc;
        if (deserializeJson(doc, _rawJSON) == DeserializationError::Ok
            && doc.is<JsonArray>()) {
            rebuildFromParsed(doc.as<JsonArrayConst>());
        }
    }

    // 3. begin() на каждом объекте
    bool ok = true;
    for (const auto& obj : _objects) {
        if (!obj->enabled()) continue;
        if (!obj->begin()) {
            Serial.printf("[ObjectManager] begin() failed: '%s'\n",
                          obj->variable().c_str());
            ok = false;
        }
    }

    // 4. Восстанавливаем состояния (relay → writeBool, var → writeFloat/Bool)
    for (const auto& obj : _objects) {
        if (!obj->enabled()) continue;
        const String& var = obj->variable();
        // Relay и VarBool
        if (savedBools.count(var)) obj->writeBool(savedBools.at(var));
        // VarFloat (и датчики — просто проигнорируют writeFloat)
        if (savedFloats.count(var) && !isnan(savedFloats.at(var)))
            obj->writeFloat(savedFloats.at(var));
    }

    // 5. Первое чтение значений в кэш
    flushValuesToCache();

    Serial.printf("[ObjectManager] initAll %s, объектов: %u\n",
                  ok ? "OK" : "с ошибками",
                  (unsigned)_objects.size());
    return ok;
}

// ================================================================== //
//  Опрос датчиков                                                    //
// ================================================================== //
void ObjectManager::readAll() {
    static int callCount = 0;
    callCount++;
    if (callCount % 10 == 0) {
        //Serial.printf("[HEAP] before readAll: %u\n", ESP.getFreeHeap());
    }
    for (const auto& obj : _objects) {
        if (!obj->enabled()) continue;
        obj->read();
        if (callCount % 10 == 0) {
            //Serial.printf("[HEAP] after %s: %u\n", obj->variable().c_str(), ESP.getFreeHeap());
        }
    }
    flushValuesToCache();
    if (callCount % 10 == 0) {
        //Serial.printf("[HEAP] after flushValuesToCache: %u\n", ESP.getFreeHeap());
    }
}

void ObjectManager::tickAll() {
    if (!lock(pdMS_TO_TICKS(10))) return;
    for (const auto& obj : _objects) {
        if (obj->enabled()) obj->tick();
    }
    unlock();
}

void ObjectManager::flushValuesToCache() {
    // ------------------------------------------------------------------ //
    // Ключевая оптимизация: пишем НАПРЯМУЮ в _floatValues/_boolValues.   //
    //                                                                    //
    // std::map::operator[]() поведение:                                  //
    //   - ключ ОТСУТСТВУЕТ → создаёт новый узел (1 alloc, только 1 раз) //
    //   - ключ СУЩЕСТВУЕТ  → возвращает ссылку, 0 аллокаций             //
    //                                                                    //
    // Итог: после первого цикла — НОЛЬ аллокаций/деаллокаций.           //
    // Старый подход с temp maps: 42 alloc + 42 free каждые 500 мс.      //
    // ------------------------------------------------------------------ //
    if (!lock(pdMS_TO_TICKS(20))) return;

    for (const auto& obj : _objects) {
        if (!obj->enabled()) continue;
        obj->readValues(_floatValues, _boolValues, _validFlags);
    }

    unlock();
}

// ================================================================== //
//  Mocking API                                                       //
// ================================================================== //
void ObjectManager::setMock(const String& variable, const String& value) {
    if (!lock()) return;
    _mocks[variable] = value;
    unlock();
}

void ObjectManager::clearMock(const String& key) {
    if (!lock(pdMS_TO_TICKS(50))) return;
    // Обязательно полная очистка ключа из map, а не присвоение ""
    _mocks.erase(key);
    unlock();
}

bool ObjectManager::isMocked(const String& variable) const {
    if (!lock(pdMS_TO_TICKS(10))) return false;
    bool exists = (_mocks.count(variable) > 0);
    unlock();
    return exists;
}


// ================================================================== //
//  Чтение (thread-safe)                                              //
// ================================================================== //
float ObjectManager::getFloat(const String& var, float def) const {
    if (!lock(pdMS_TO_TICKS(50))) return def;

    // 1. Проверка Mock
    auto mockIt = _mocks.find(var);
    if (mockIt != _mocks.end()) {
        const String& val = mockIt->second;
        
        // Если мок — это булева строка или пустая строка,
        // getFloat ДОЛЖЕН вернуть def (NAN), чтобы отрисовка ушла в getBool()!
        if (val.equalsIgnoreCase("true") || val.equalsIgnoreCase("false") ||
            val.equalsIgnoreCase("on")   || val.equalsIgnoreCase("off")   ||
            val.isEmpty()) {
            unlock();
            return def; 
        }

        float mockVal = val.toFloat();
        unlock();
        return mockVal;
    }

    // 2. Чтение реального float
    auto it = _floatValues.find(var);
    float v = (it == _floatValues.end() || isnan(it->second)) ? def : it->second;

    unlock();
    return v;
}

bool ObjectManager::getBool(const String& var, bool def) const {
    if (!lock(pdMS_TO_TICKS(50))) return def;

    // 1. Проверка Mock
    auto mockIt = _mocks.find(var);
    if (mockIt != _mocks.end()) {
        const String& val = mockIt->second;
        bool mockVal = (val.equalsIgnoreCase("true") || val == "1" || val.equalsIgnoreCase("on"));
        unlock();
        return mockVal;
    }

    // 2. Чтение реального bool
    auto it = _boolValues.find(var);
    bool v = (it == _boolValues.end()) ? def : it->second;

    unlock();
    return v;
}

bool ObjectManager::isValid(const String& var) const {
    if (!lock(pdMS_TO_TICKS(50))) return false;

    // Если есть мок — значение всегда валидно
    if (_mocks.find(var) != _mocks.end()) {
        unlock();
        return true;
    }

    // Проверка реального float
    auto floatIt = _floatValues.find(var);
    if (floatIt != _floatValues.end()) {
        bool valid = !isnan(floatIt->second);
        unlock();
        return valid;
    }

    // Проверка реального bool
    auto boolIt = _boolValues.find(var);
    if (boolIt != _boolValues.end()) {
        unlock();
        return true;
    }

    unlock();
    return false;
}

bool ObjectManager::hasVariable(const String& var) const {
    if (!lock(pdMS_TO_TICKS(50))) return false;
    bool has = _floatValues.count(var) || _boolValues.count(var);
    unlock();
    return has;
}

// ================================================================== //
//  Запись                                                            //
// ================================================================== //
bool ObjectManager::setRelay(const String& var, bool state) {
    for (const auto& obj : _objects) {
        if (obj->variable() != var || !obj->enabled()) continue;
        if (obj->typeName() != "relay") continue;
        bool changed = true;
        if (lock(pdMS_TO_TICKS(20))) {
            auto it = _boolValues.find(var);
            if (it != _boolValues.end() && it->second == state) changed = false;
            unlock();
        }
        if (!changed) return true;
        obj->writeBool(state);
        if (lock(pdMS_TO_TICKS(20))) {
            _boolValues[var] = state;
            _validFlags[var] = true;
            unlock();
        }
        Serial.printf("[ObjectManager] %s → %s\n", var.c_str(), state ? "ВКЛ" : "ВЫКЛ");
        return true;
    }
    return false;
}

bool ObjectManager::setGlobalFloat(const String& var, float val) {
    for (const auto& obj : _objects) {
        if (obj->variable() != var || !obj->enabled()) continue;
        if (!obj->writeFloat(val)) return false;
        if (lock(pdMS_TO_TICKS(20))) {
            _floatValues[var] = val;
            _validFlags [var] = true;
            unlock();
        }
        return true;
    }
    return false;
}

bool ObjectManager::setGlobalBool(const String& var, bool val) {
    for (const auto& obj : _objects) {
        if (obj->variable() != var || !obj->enabled()) continue;
        if (!obj->writeBool(val)) return false;
        if (lock(pdMS_TO_TICKS(20))) {
            _boolValues[var] = val;
            _validFlags[var] = true;
            unlock();
        }
        return true;
    }
    return false;
}

// ================================================================== //
//  CRUD                                                              //
// ================================================================== //
bool ObjectManager::addObject(const String& objectJSON) {
    JsonDocument doc;
    if (deserializeJson(doc, objectJSON) != DeserializationError::Ok) return false;

    String newId  = doc["id"]       | "";
    String newVar = doc["variable"] | "";
    for (const auto& o : _objects) {
        if (o->id() == newId || o->variable() == newVar) {
            Serial.printf("[ObjectManager] addObject: дублирование '%s'\n",
                          newId.c_str());
            return false;
        }
    }

    AbstractDeviceObject* raw = ObjectRegistry::instance().create(doc.as<JsonObjectConst>());
    if (!raw) return false;

    _objects.emplace_back(raw);  // unique_ptr берёт владение
    AbstractDeviceObject* obj = _objects.back().get();  // не-владеющий указатель для begin()

    // Обновляем _rawJSON
    _rawJSON = toJSON();
    saveToLittleFS();

    if (obj->enabled()) {
        obj->begin();
        flushValuesToCache();
    }
    return true;
}

bool ObjectManager::removeObject(const String& id) {
    for (auto it = _objects.begin(); it != _objects.end(); ++it) {
        if ((*it)->id() != id) continue;
        const String var = (*it)->variable();
_objects.erase(it);
        if (lock(pdMS_TO_TICKS(20))) {
            _floatValues.erase(var);
            _boolValues .erase(var);
            _validFlags .erase(var);
            _mocks      .erase(var);
            unlock();
        }
        _rawJSON = toJSON();
        saveToLittleFS();
        return true;
    }
    return false;
}

bool ObjectManager::replaceAll(const String& jsonArray) {
    // Загружаем JSON и сохраняем в файл
    if (!loadFromJSON(jsonArray)) return false;
    saveToLittleFS();
    
    // Пересоздаём объекты, но не возвращаем результат initAll()
    // initAll() уже вызывается внутри и печатает ошибки в Serial,
    // но не должна блокировать успешный ответ клиенту.
    initAll();
    return true;  // всегда true, если JSON был валидным
}

// Получить объект
AbstractDeviceObject* ObjectManager::getObject(const String& variable) const {
    if (!lock(pdMS_TO_TICKS(50))) return nullptr;
    for (const auto& obj : _objects) {
        if (obj->variable() == variable) {
            Serial.printf("[ObjectManager] getObject found: %s\n", variable.c_str());
            unlock();
            return obj.get();
        }
    }
    unlock();
    Serial.printf("[ObjectManager] getObject NOT found: %s\n", variable.c_str());
    return nullptr;
}

// ================================================================== //
//  Variables snapshot (для API)                                      //
// ================================================================== //
String ObjectManager::getVariablesJSON(bool includeDisabled) const {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    for (const auto& obj : _objects) {
        if (!includeDisabled && !obj->enabled()) continue;
        JsonObject v = arr.add<JsonObject>();
        v["id"]       = obj->id();
        v["variable"] = obj->variable();
        v["name"]     = obj->name();
        v["type"]     = obj->typeName();
        v["enabled"]  = obj->enabled();

        const String& tn     = obj->typeName();
        const String& varKey = obj->variable();

        // Проверяем мок прямо в ObjectManager
        bool mocked = isMocked(varKey);
        v["isMocked"] = mocked;

        if (tn == "relay" || tn == "var_bool") {
            v["valueType"] = "bool";
            if (tn == "var_bool") v["global"] = true;
            v["value"]     = getBool(varKey); // Сам вызовет мок, если он есть!
        } else {
            v["valueType"] = "float";
            if (tn == "var_float") v["global"] = true;

            float val = getFloat(varKey, NAN); // Сам вызовет мок!
            
            if (isnan(val)) {
                v["value"] = nullptr;
                v["valid"] = false;
            } else {
                v["value"] = serialized(String(val, 2));
                v["valid"] = true;
            }
            v["unit"] = obj->unit();
        }
    }

    String out;
    serializeJson(doc, out);
    return out;
}

// ================================================================== //
//  Вспомогательные                                                   //
// ================================================================== //
// clearObjects() удалён: _objects.clear() через unique_ptr освобождает память автоматически

void ObjectManager::rebuildFromParsed(JsonArrayConst arr) {
    auto& reg = ObjectRegistry::instance();
    for (JsonObjectConst src : arr) {
        // unique_ptr: если create() вернул nullptr, push_back не вызывается
        AbstractDeviceObject* raw = reg.create(src);
        if (raw) _objects.emplace_back(raw);
    }
    Serial.printf("[ObjectManager] Пересоздано объектов: %u\n",
                  (unsigned)_objects.size());
}