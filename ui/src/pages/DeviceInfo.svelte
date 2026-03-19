<!--
  This program is free software; you can use it, redistribute it
  and / or modify it under the terms of the GNU General Public License
  (GPL) as published by the Free Software Foundation; either version 3
  of the License or (at your option) any later version.
-->
<script>
    import { onMount } from 'svelte';
    import * as api from '../lib/api.js';

    let version = null;
    let wifiInfo = null;
    let modemInfo = null;
    let dtcs = null;

    onMount(async () => {
        [version, wifiInfo, modemInfo, dtcs] = await Promise.all([
            api.version().catch(() => null),
            api.wifiInfo().catch(() => null),
            api.modemInfo().catch(() => null),
            api.dtcs().catch(() => null),
        ]);
    });

    function calcRSSI(signalQuality) {
        const sq = parseInt(signalQuality);
        if (sq > 0 && sq <= 32) {
            return (111 - sq * 2 - 2) * -1;
        }
        return sq;
    }
</script>

<div id="deviceInfo">
    {#if version}
        <fieldset>
            <legend>Firmware</legend>
            <dl class="row">
                <dt class="col-sm-3">Version</dt>
                <dd class="col-sm-9">{version}</dd>
            </dl>
        </fieldset>
    {/if}
    {#if wifiInfo}
        <fieldset>
            <legend>WiFi Info</legend>
            <dl class="row">
                <dt class="col-sm-3">SSID</dt>
                <dd class="col-sm-9">{wifiInfo.SSID}</dd>
                <dt class="col-sm-3">IP</dt>
                <dd class="col-sm-9">{wifiInfo.ip}</dd>
                <dt class="col-sm-3">MAC</dt>
                <dd class="col-sm-9">{wifiInfo.mac}</dd>
            </dl>
        </fieldset>
    {/if}
    {#if modemInfo}
        <fieldset>
            <legend>Modem Info</legend>
            <dl class="row">
                <dt class="col-sm-3">Name</dt>
                <dd class="col-sm-9">{modemInfo.name}</dd>
                <dt class="col-sm-3">Signal Quality</dt>
                <dd class="col-sm-9">{calcRSSI(modemInfo.signalQuality)} dBm</dd>
                <dt class="col-sm-3">IP</dt>
                <dd class="col-sm-9">{modemInfo.ip}</dd>
                <dt class="col-sm-3">IMEI</dt>
                <dd class="col-sm-9">{modemInfo.IMEI}</dd>
                <dt class="col-sm-3">IMSI</dt>
                <dd class="col-sm-9">{modemInfo.IMSI}</dd>
                <dt class="col-sm-3">CCID</dt>
                <dd class="col-sm-9">{modemInfo.CCID}</dd>
            </dl>
        </fieldset>
    {/if}
    {#if dtcs && dtcs.dtc && dtcs.dtc.length > 0}
        <fieldset>
            <legend>Diagnostic Trouble Codes</legend>
            <dl class="row">
                {#each dtcs.dtc as dtc}
                    <dt>{dtc}</dt>
                {/each}
            </dl>
        </fieldset>
    {/if}
</div>
