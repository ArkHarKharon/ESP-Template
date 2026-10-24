import { fetchConfig, saveConfig } from './api.js';
import { ENDPOINTS } from './config.js';

// ------------------------------------------------------------------
//  Вспомогательные функции
// ------------------------------------------------------------------

function setValue(id, value) {
    const el = document.getElementById(id);
    if (!el || value === undefined || value === null) return;
    el.value = value;
}

function showStatus(message, isError = false) {
    let toast = document.getElementById('appStatus');
    if (!toast) {
        toast = document.createElement('div');
        toast.id = 'appStatus';
        toast.style.cssText =
            'position:fixed;left:20px;bottom:20px;z-index:1000;padding:10px 16px;' +
            'border-radius:4px;color:#fff;font-size:14px;max-width:calc(100% - 40px);' +
            'box-shadow:0 2px 8px rgba(0,0,0,.25);transition:opacity .3s;';
        document.body.appendChild(toast);
    }
    toast.textContent = message;
    toast.style.background = isError ? '#c0392b' : '#27ae60';
    toast.style.opacity = '1';
    clearTimeout(toast._hideTimer);
    toast._hideTimer = setTimeout(() => { toast.style.opacity = '0'; }, 4000);
}

// ------------------------------------------------------------------
//  Заполнение форм данными конфигурации
// ------------------------------------------------------------------

function populateForms(data) {
    if (!data) return;

    // Wi-Fi: ssid, password, apSsid, apPassword
    const wifi = data.wifi || {};
    setValue('ssid', wifi.ssid);
    setValue('password', wifi.password);
    setValue('apSsid', wifi.apSsid);
    setValue('apPassword', wifi.apPassword);

    // Общее: deviceName
    const device = data.device || {};
    setValue('deviceName', device.deviceName);

    // Задержки
    const timeouts = data.timeouts || {};
    setValue('objectsReadTimeoutMs', timeouts.objectsReadTimeoutMs);
    setValue('wiFiTxIntervalMs', timeouts.wiFiTxIntervalMs);

    // Интеграции: servers[0] -> serverUrl / serverToken
    const integrations = data.integrations || {};
    const firstServer = Array.isArray(integrations.servers) ? integrations.servers[0] : null;
    if (firstServer) {
        setValue('serverUrl', firstServer.url);
        setValue('serverToken', firstServer.token);
    }
}

async function loadObjects() {
    try {
        const response = await fetch(ENDPOINTS.getObjects);
        const pre = document.getElementById('objectsJson');
        if (!pre) return;

        if (response.ok) {
            const objects = await response.json();
            pre.textContent = JSON.stringify(objects, null, 2);
        } else {
            pre.textContent = `Ошибка загрузки объектов: HTTP ${response.status}`;
        }
    } catch (error) {
        console.error('loadObjects error:', error);
        const pre = document.getElementById('objectsJson');
        if (pre) pre.textContent = 'Ошибка сети при загрузке объектов.';
    }
}

// ------------------------------------------------------------------
//  Сохранение секций конфигурации
// ------------------------------------------------------------------

async function saveWifi() {
    const payload = {
        ssid: document.getElementById('ssid')?.value ?? '',
        password: document.getElementById('password')?.value ?? '',
        apSsid: document.getElementById('apSsid')?.value ?? '',
        apPassword: document.getElementById('apPassword')?.value ?? ''
    };
    const result = await saveConfig(ENDPOINTS.saveWifi, payload);
    showStatus(result.message, !result.success);
}

async function saveGeneral() {
    const payload = {
        deviceName: document.getElementById('deviceName')?.value ?? ''
    };
    const result = await saveConfig(ENDPOINTS.saveGeneral, payload);
    showStatus(result.message, !result.success);
}

async function saveTimeouts() {
    const payload = {
        objectsReadTimeoutMs: Number(document.getElementById('objectsReadTimeoutMs')?.value ?? 0),
        wiFiTxIntervalMs: Number(document.getElementById('wiFiTxIntervalMs')?.value ?? 0)
    };
    const result = await saveConfig(ENDPOINTS.saveTimeouts, payload);
    showStatus(result.message, !result.success);
}

async function saveIntegrations() {
    const payload = {
        servers: [{
            url: document.getElementById('serverUrl')?.value ?? '',
            token: document.getElementById('serverToken')?.value ?? ''
        }]
    };
    const result = await saveConfig(ENDPOINTS.saveIntegrations, payload);
    showStatus(result.message, !result.success);
}

async function saveAll() {
    await Promise.all([saveWifi(), saveGeneral(), saveTimeouts(), saveIntegrations()]);
    showStatus('Все настройки сохранены.');
}

// ------------------------------------------------------------------
//  Инициализация приложения
// ------------------------------------------------------------------

async function initApp() {
    const splashScreen = document.getElementById('splashScreen');
    const saveBtn = document.getElementById('saveAllBtn');
    const hamburger = document.getElementById('hamburger');

    if (splashScreen) splashScreen.style.display = '';
    if (saveBtn) saveBtn.style.display = '';
    if (hamburger) hamburger.style.display = '';

    try {
        const data = await fetchConfig();
        populateForms(data);
        await loadObjects();
        showStatus('Конфигурация загружена.');
    } catch (e) {
        console.error(e);
        showStatus('Не удалось загрузить конфигурацию устройства.', true);
    } finally {
        if (splashScreen) splashScreen.style.display = 'none';
    }
}

// Обработчики форм
document.getElementById('wifiForm')?.addEventListener('submit', (e) => {
    e.preventDefault();
    saveWifi();
});

document.getElementById('generalForm')?.addEventListener('submit', (e) => {
    e.preventDefault();
    saveGeneral();
});

document.getElementById('timeoutsForm')?.addEventListener('submit', (e) => {
    e.preventDefault();
    saveTimeouts();
});

document.getElementById('integrationsForm')?.addEventListener('submit', (e) => {
    e.preventDefault();
    saveIntegrations();
});

document.getElementById('saveAllBtn')?.addEventListener('click', (e) => {
    e.preventDefault();
    saveAll();
});

// Обработка навигации
document.querySelectorAll('.menu-item').forEach(item => {
    item.addEventListener('click', () => {
        document.querySelectorAll('.menu-item').forEach(i => i.classList.remove('active'));
        document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
        item.classList.add('active');
        const tab = document.getElementById(item.dataset.tab);
        if (tab) tab.classList.add('active');
    });
});

// Запуск
document.addEventListener('DOMContentLoaded', () => {
    initApp();
});

