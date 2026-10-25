import {
    fetchConfig, saveConfig, fetchVariables, setVariable,
    addObject, deleteObject, setMock, clearMock
} from './api.js';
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
//  Переменные (var_float / var_bool)
// ------------------------------------------------------------------

function makeCell(text) {
    const td = document.createElement('td');
    td.textContent = text;
    return td;
}

function renderVariables(list) {
    const tbody = document.getElementById('variablesBody');
    if (!tbody) return;
    tbody.innerHTML = '';

    // Вкладка управляет только глобальными переменными.
    const vars = (Array.isArray(list) ? list : [])
        .filter(v => v.type === 'var_float' || v.type === 'var_bool');

    if (vars.length === 0) {
        const tr = document.createElement('tr');
        const td = document.createElement('td');
        td.colSpan = 8;
        td.className = 'empty-row';
        td.textContent = 'Переменных нет.';
        tr.appendChild(td);
        tbody.appendChild(tr);
        return;
    }

    vars.forEach(v => {
        const enabled = v.enabled !== false;
        const tr = document.createElement('tr');
        if (v.isMocked) tr.classList.add('mocked');
        if (!enabled) tr.classList.add('disabled');

        tr.appendChild(makeCell(v.id ?? ''));
        tr.appendChild(makeCell(v.name ?? ''));
        tr.appendChild(makeCell(v.variable ?? ''));
        tr.appendChild(makeCell(v.type ?? ''));
        tr.appendChild(makeCell(enabled ? 'да' : 'нет'));

        const valueTd = document.createElement('td');
        const valueInput = document.createElement('input');
        if (v.valueType === 'bool') {
            valueInput.type = 'checkbox';
            valueInput.checked = Boolean(v.value);
        } else {
            valueInput.type = 'number';
            valueInput.step = 'any';
            valueInput.value = (v.valid === false || v.value === null) ? '' : v.value;
        }
        valueInput.disabled = !enabled;
        valueTd.appendChild(valueInput);
        if (v.unit) {
            const unit = document.createElement('span');
            unit.textContent = ` ${v.unit}`;
            valueTd.appendChild(unit);
        }
        tr.appendChild(valueTd);

        tr.appendChild(makeCell(v.isMocked ? 'активен' : '—'));

        const actionsTd = document.createElement('td');
        actionsTd.className = 'actions';

        const setBtn = document.createElement('button');
        setBtn.type = 'button';
        setBtn.textContent = 'Записать';
        setBtn.disabled = !enabled;
        setBtn.addEventListener('click', async () => {
            const value = v.valueType === 'bool' ? valueInput.checked : Number(valueInput.value);
            if (v.valueType !== 'bool' && valueInput.value === '') {
                showStatus('Введите значение.', true);
                return;
            }
            const result = await setVariable(v.variable, value);
            showStatus(result.message, !result.success);
            if (result.success) await loadVariables();
        });
        actionsTd.appendChild(setBtn);

        const mockBtn = document.createElement('button');
        mockBtn.type = 'button';
        mockBtn.className = 'secondary';
        mockBtn.textContent = v.isMocked ? 'Снять мок' : 'Мок';
        mockBtn.disabled = !enabled;
        mockBtn.addEventListener('click', async () => {
            let result;
            if (v.isMocked) {
                result = await clearMock(v.variable);
            } else {
                const raw = prompt(
                    `Значение мока для «${v.variable}»:`,
                    v.valueType === 'bool' ? String(Boolean(v.value)) : String(v.value ?? '')
                );
                if (raw === null) return;
                result = await setMock(v.variable, raw.trim());
            }
            showStatus(result.message, !result.success);
            if (result.success) await loadVariables();
        });
        actionsTd.appendChild(mockBtn);

        const delBtn = document.createElement('button');
        delBtn.type = 'button';
        delBtn.className = 'danger';
        delBtn.textContent = 'Удалить';
        delBtn.addEventListener('click', async () => {
            if (!confirm(`Удалить переменную «${v.variable}» (${v.id})?`)) return;
            const result = await deleteObject(v.id);
            showStatus(result.message, !result.success);
            if (result.success) await Promise.all([loadVariables(), loadObjects()]);
        });
        actionsTd.appendChild(delBtn);

        tr.appendChild(actionsTd);
        tbody.appendChild(tr);
    });
}

async function loadVariables() {
    const list = await fetchVariables();
    const tbody = document.getElementById('variablesBody');
    if (list === null) {
        if (tbody) {
            tbody.innerHTML =
                '<tr><td colspan="8" class="empty-row">Не удалось загрузить переменные.</td></tr>';
        }
        return;
    }
    renderVariables(list);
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
//  Добавление переменной
// ------------------------------------------------------------------

function syncInitialFieldVisibility() {
    const type = document.getElementById('newVarType')?.value;
    const isBool = type === 'var_bool';
    const floatGroup = document.getElementById('initialFloatGroup');
    const boolGroup = document.getElementById('initialBoolGroup');
    const unitGroup = document.getElementById('unitGroup');
    if (floatGroup) floatGroup.style.display = isBool ? 'none' : '';
    if (boolGroup) boolGroup.style.display = isBool ? '' : 'none';
    if (unitGroup) unitGroup.style.display = isBool ? 'none' : '';
}

async function submitAddVariable() {
    const type = document.getElementById('newVarType')?.value ?? 'var_float';
    const id = document.getElementById('newVarId')?.value.trim() ?? '';
    const name = document.getElementById('newVarName')?.value.trim() ?? '';
    const variable = document.getElementById('newVarVariable')?.value.trim() ?? '';
    const description = document.getElementById('newVarDescription')?.value.trim() ?? '';
    const unit = document.getElementById('newVarUnit')?.value.trim() ?? '';

    if (!id || !name || !variable) {
        showStatus('Заполните ID, имя и переменную.', true);
        return;
    }

    const config = { description };
    if (type === 'var_bool') {
        config.initial = document.getElementById('newVarInitialBool')?.value === 'true';
    } else {
        config.initial = Number(document.getElementById('newVarInitialFloat')?.value ?? 0);
        config.unit = unit;
    }

    // Новые переменные создаются активными: выключенные не участвуют в опросе
    // и не отображались бы в снимке без параметра all=1.
    const result = await addObject({ id, name, type, variable, enabled: true, config });
    showStatus(result.message, !result.success);

    if (result.success) {
        document.getElementById('addVariableForm')?.reset();
        syncInitialFieldVisibility();
        await Promise.all([loadVariables(), loadObjects()]);
    }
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
        await Promise.all([loadObjects(), loadVariables()]);
        syncInitialFieldVisibility();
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

document.getElementById('addVariableForm')?.addEventListener('submit', (e) => {
    e.preventDefault();
    submitAddVariable();
});

document.getElementById('newVarType')?.addEventListener('change', syncInitialFieldVisibility);

// Обработка навигации
document.querySelectorAll('.menu-item').forEach(item => {
    item.addEventListener('click', () => {
        document.querySelectorAll('.menu-item').forEach(i => i.classList.remove('active'));
        document.querySelectorAll('.tab-content').forEach(c => c.classList.remove('active'));
        item.classList.add('active');
        const tab = document.getElementById(item.dataset.tab);
        if (tab) tab.classList.add('active');
        if (item.dataset.tab === 'variables') loadVariables();
    });
});

// Запуск
document.addEventListener('DOMContentLoaded', () => {
    initApp();
});

