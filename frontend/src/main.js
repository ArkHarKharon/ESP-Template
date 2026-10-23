import { fetchConfig } from './api.js';

// Инициализация приложения
async function initApp() {
    const splashScreen = document.getElementById('splashScreen');
    const saveBtn = document.getElementById('saveAllBtn');
    const hamburger = document.getElementById('hamburger');

    if (splashScreen) splashScreen.style.display = '';
    if (saveBtn) saveBtn.style.display = '';
    if (hamburger) hamburger.style.display = '';

    try {
        const data = await fetchConfig();
        if (data) {
            console.log('Config loaded:', data);
            // TODO: Update UI with data
        }
    } catch (e) {
        console.error(e);
    } finally {
        if (splashScreen) splashScreen.style.display = 'none';
    }
}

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
