import { CONFIG_SECTIONS, ENDPOINTS } from './config.js';

export async function fetchConfig() {
    try {
        const results = await Promise.all(
            CONFIG_SECTIONS.map(s =>
                fetch(`/api/config?section=${s}`)
                    .then(r => r.ok ? r.json() : null)
                    .catch(() => null)
            )
        );

        const data = {};
        CONFIG_SECTIONS.forEach((s, i) => { if (results[i]) data[s] = results[i]; });
        return Object.keys(data).length ? data : null;
    } catch (error) {
        console.error('fetchConfig error:', error);
        return null;
    }
}

export async function saveConfig(endpoint, data) {
    try {
        const jsonOutput = JSON.stringify(data, null, 2);
        console.log(`Saving to ${endpoint}:`, jsonOutput);

        const response = await fetch(endpoint, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: jsonOutput
        });

        if (response.ok) {
            return { success: true, message: 'Данные успешно отправлены.' };
        } else {
            return { success: false, message: `Ошибка сохранения. Статус: ${response.status}` };
        }
    } catch (error) {
        console.error('Save error:', error);
        return { success: false, message: 'Ошибка сети при сохранении.' };
    }
}

// ------------------------------------------------------------------
//  NoCode API: объекты и переменные
// ------------------------------------------------------------------

async function requestJson(endpoint, options = {}) {
    try {
        const response = await fetch(endpoint, options);
        let payload = null;
        try { payload = await response.json(); } catch { /* тело может быть пустым */ }

        if (response.ok) {
            return { success: true, data: payload, message: payload?.msg || 'Готово.' };
        }
        return {
            success: false,
            data: payload,
            message: payload?.msg || `Ошибка. Статус: ${response.status}`
        };
    } catch (error) {
        console.error(`Request error (${endpoint}):`, error);
        return { success: false, message: 'Ошибка сети.' };
    }
}

function postJson(endpoint, data) {
    return requestJson(endpoint, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(data)
    });
}

export async function fetchVariables() {
    const result = await requestJson(ENDPOINTS.getVariables);
    return result.success && Array.isArray(result.data) ? result.data : null;
}

export function setVariable(variable, value) {
    return postJson(ENDPOINTS.setVariable, { variable, value });
}

export function addObject(object) {
    return postJson(ENDPOINTS.addObject, object);
}

export function deleteObject(id) {
    return postJson(ENDPOINTS.deleteObject, { id });
}

export function setMock(variable, value) {
    return postJson(ENDPOINTS.setMock, { key: variable, value: String(value) });
}

export function clearMock(variable) {
    return postJson(ENDPOINTS.clearMock, { key: variable });
}
