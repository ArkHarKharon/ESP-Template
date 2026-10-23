// config.js — централизованная конфигурация приложения

export const ENDPOINTS = {
    saveWifi:         '/api/config?section=wifi',
    saveGeneral:      '/api/config?section=device',
    saveTimeouts:     '/api/config?section=timeouts',
    saveIntegrations: '/api/config?section=integrations',
    saveObjects:      '/api/config?section=objects',
    getObjects:       '/api/objects',
    restart:          '/api/system/restart'
};

export const CONFIG_SECTIONS = ['wifi', 'device', 'timeouts', 'integrations', 'hardware'];
