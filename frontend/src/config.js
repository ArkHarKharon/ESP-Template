// config.js — централизованная конфигурация приложения

export const ENDPOINTS = {
    saveWifi:         '/api/config?section=wifi',
    saveGeneral:      '/api/config?section=device',
    saveTimeouts:     '/api/config?section=timeouts',
    saveIntegrations: '/api/config?section=integrations',
    // Объекты не являются секцией конфига: читаются и заменяются через NoCodeAPI.
    getObjects:       '/api/nocode/objects',
    replaceObjects:   '/api/nocode/objects/replace',
    restart:          '/api/system/restart'
};

export const CONFIG_SECTIONS = ['wifi', 'device', 'timeouts', 'integrations', 'hardware'];
