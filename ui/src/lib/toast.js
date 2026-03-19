/*
 * This program is free software; you can use it, redistribute it
 * and / or modify it under the terms of the GNU General Public License
 * (GPL) as published by the Free Software Foundation; either version 3
 * of the License or (at your option) any later version.
 */
import { writable } from 'svelte/store';

export const toasts = writable([]);

export function showToast({ text, classname = '', delay = 5000 }) {
    const id = Date.now() + Math.random();
    toasts.update(t => [...t, { id, text, classname, delay }]);
    setTimeout(() => {
        toasts.update(t => t.filter(x => x.id !== id));
    }, delay);
}
