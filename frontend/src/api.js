import { CONFIG_SECTIONS } from './config.js';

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
