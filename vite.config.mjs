/*
 * This program is free software; you can use it, redistribute it
 * and / or modify it under the terms of the GNU General Public License
 * (GPL) as published by the Free Software Foundation; either version 3
 * of the License or (at your option) any later version.
 */
import { defineConfig } from 'vite';
import { svelte } from '@sveltejs/vite-plugin-svelte';
import compression from 'vite-plugin-compression2';

export default defineConfig({
    root: 'ui',
    plugins: [
        svelte(),
        compression({
            algorithm: 'gzip',
            exclude: [/\.(gz)$/],
            compressionOptions: { level: 9 },
        }),
    ],
    build: {
        outDir: '../data/public',
        emptyOutDir: true,
        sourcemap: false,
        rollupOptions: {
            output: {
                entryFileNames: 'app.[hash].js',
                chunkFileNames: '[hash].js',
                assetFileNames: '[name].[hash][extname]',
            },
        },
    },
    css: {
        preprocessorOptions: {
            scss: {
                includePaths: ['ui/src/scss'],
                silenceDeprecations: ['import', 'legacy-js-api', 'global-builtin'],
            },
        },
    },
    server: {
        host: '0.0.0.0',
        proxy: {
            '/api': 'http://localhost:3000',
        },
    },
});
