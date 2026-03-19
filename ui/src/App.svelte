<!--
  This program is free software; you can use it, redistribute it
  and / or modify it under the terms of the GNU General Public License
  (GPL) as published by the Free Software Foundation; either version 3
  of the License or (at your option) any later version.
-->
<script>
    import { onMount } from 'svelte';
    import Router, { link, location } from 'svelte-spa-router';
    import DeviceInfo from './pages/DeviceInfo.svelte';
    import Settings from './pages/Settings.svelte';
    import OBDStates from './pages/OBDStates.svelte';
    import OTA from './pages/OTA.svelte';
    import Toast from './components/Toast.svelte';
    import * as api from './lib/api.js';

    const routes = {
        '/': DeviceInfo,
        '/settings': Settings,
        '/states': OBDStates,
        '/ota': OTA,
    };

    let otaEnabled = false;
    let colorScheme = null;

    const prefersColorScheme = window.matchMedia('(prefers-color-scheme: dark)').matches
        ? 'dark'
        : 'light';

    onMount(async () => {
        colorScheme = window.localStorage.getItem('colorScheme');
        document.documentElement.setAttribute('data-ui-theme', colorScheme || prefersColorScheme);
        otaEnabled = await api.otaEnabled();
    });

    function switchColorScheme() {
        colorScheme = colorScheme === 'light' ? 'dark' : 'light';
        window.localStorage.setItem('colorScheme', colorScheme);
        document.documentElement.setAttribute('data-ui-theme', colorScheme);
    }

    function rebootConfirm() {
        if (window.confirm('Are you sure you want to reboot?')) {
            api.reboot();
        }
    }
</script>

<Toast />
<header>
    <nav class="navbar">
        <ul class="navbar-nav">
            <li class:active={$location === '/'}>
                <a href="/" use:link>Info</a>
            </li>
            <li class:active={$location === '/settings'}>
                <a href="/settings" use:link>Settings</a>
            </li>
            <li class:active={$location === '/states'}>
                <a href="/states" use:link>OBD</a>
            </li>
            {#if otaEnabled}
                <li class:active={$location === '/ota'}>
                    <a href="/ota" use:link>OTA</a>
                </li>
            {/if}
        </ul>
        <ul class="navbar-nav">
            <li>
                <a title="Switch Color Scheme" href="javascript:void(0)"
                   on:click={switchColorScheme}>
                    <strong>{colorScheme === 'light' ? '◐' : '◑'}</strong>
                </a>
            </li>
            <li>
                <a title="Reboot" href="javascript:void(0)" on:click={rebootConfirm}>
                    <strong>⏻</strong>
                </a>
            </li>
        </ul>
    </nav>
</header>
<main id="content" class="container">
    <Router {routes} />
</main>
