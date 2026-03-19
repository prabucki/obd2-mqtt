/*
 * This program is free software; you can use it, redistribute it
 * and / or modify it under the terms of the GNU General Public License
 * (GPL) as published by the Free Software Foundation; either version 3
 * of the License or (at your option) any later version.
 */

export async function configuration() {
    const res = await fetch('configuration.json');
    if (!res.ok) throw new Error('Failed to fetch configuration');
    return res.json();
}

export async function reboot() {
    await fetch('/api/reboot?reboot=true', { method: 'POST' });
}

export async function version() {
    const res = await fetch('/api/version');
    if (!res.ok) throw new Error('Failed to fetch version');
    return res.text();
}

export async function wifiInfo() {
    const res = await fetch('/api/wifi');
    if (!res.ok) throw new Error('Failed to fetch wifi info');
    return res.json();
}

export async function modemInfo() {
    const res = await fetch('/api/modem');
    if (!res.ok) throw new Error('Failed to fetch modem info');
    return res.json();
}

export async function dtcs() {
    const res = await fetch('/api/DTCs');
    if (!res.ok) throw new Error('Failed to fetch DTCs');
    return res.json();
}

export async function settings() {
    const res = await fetch('/api/settings');
    if (!res.ok) throw new Error('Failed to fetch settings');
    return res.json();
}

export async function updateSettings(data) {
    const res = await fetch('/api/settings', {
        method: 'PUT',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(data),
    });
    if (!res.ok) throw new Error('Failed to update settings');
}

export async function states() {
    const res = await fetch('/api/states');
    if (!res.ok) throw new Error('Failed to fetch states');
    return res.json();
}

export async function updateStates(data) {
    const res = await fetch('/api/states', {
        method: 'PUT',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify(data),
    });
    if (!res.ok) throw new Error('Failed to update states');
}

export async function canDeepSleep() {
    const res = await fetch('/api/canDeepSleep');
    if (!res.ok) return { canDeepSleep: false };
    return res.json();
}

export async function discoveredDevices() {
    const res = await fetch('/api/discoveredDevices');
    if (!res.ok) return { device: [] };
    return res.json();
}

export async function otaEnabled() {
    try {
        const res = await fetch('/api/ota/status');
        return res.status === 200;
    } catch {
        return false;
    }
}

export async function otaStart(mode = 'fw') {
    const res = await fetch(`/api/ota/start?mode=${mode}`);
    if (!res.ok) throw new Error('Failed to start OTA');
    return res.text();
}

export function otaUpload(file, onProgress) {
    return new Promise((resolve, reject) => {
        const xhr = new XMLHttpRequest();
        const formData = new FormData();
        formData.append('file', file, file.name);

        xhr.upload.addEventListener('progress', (e) => {
            if (e.lengthComputable && onProgress) {
                onProgress(Math.round((100 * e.loaded) / e.total));
            }
        });

        xhr.addEventListener('load', () => {
            if (xhr.status === 200) {
                if (onProgress) onProgress(100);
                resolve(xhr.status);
            } else {
                reject(new Error(xhr.responseText || 'Upload failed'));
            }
        });

        xhr.addEventListener('error', () => reject(new Error('Network error during upload')));

        xhr.open('POST', '/api/ota/upload');
        xhr.send(formData);
    });
}
