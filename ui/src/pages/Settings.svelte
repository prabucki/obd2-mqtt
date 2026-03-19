<!--
  This program is free software; you can use it, redistribute it
  and / or modify it under the terms of the GNU General Public License
  (GPL) as published by the Free Software Foundation; either version 3
  of the License or (at your option) any later version.
-->
<script>
    import { onMount } from 'svelte';
    import * as api from '../lib/api.js';
    import { showToast } from '../lib/toast.js';
    import {
        NetworkMode, OBD2Protocol, MQTTIdentifierType, MQTTProtocol,
        DEVICE_WITH_NETWORK_MODE, dataIntervals, diagnosticIntervals,
        discoveryIntervals, locationIntervals, stripEmptyProps,
    } from '../lib/definitions.js';

    let configuration = null;
    let canDeepSleep = false;
    let discoveredDevices = [];

    let form = {
        general: { sleepTimeout: 300, sleepDuration: 3600 },
        wifi: { ssid: '', password: '' },
        mobile: { networkMode: NetworkMode.AUTO, pin: '', apn: '', username: '', password: '' },
        obd2: {
            disable: false, name: '', mac: '', checkPIDSupport: false,
            debug: false, specifyNumResponses: true, protocol: OBD2Protocol.AUTOMATIC,
        },
        mqtt: {
            idType: MQTTIdentifierType.MAC, idSuffix: '', protocol: MQTTProtocol.MQTT,
            hostname: '', port: 1883, secure: false, username: '', password: '',
            allowOffline: false, dataInterval: 1, diagnosticInterval: 30,
            discoveryInterval: 1800, locationInterval: 30,
        },
    };

    let errors = {};
    let showTypeahead = false;
    let typeaheadItems = [];
    let downloadHref = '';

    onMount(async () => {
        configuration = await api.configuration().catch(() => null);

        const [sleep, settings, devices] = await Promise.all([
            api.canDeepSleep().catch(() => ({ canDeepSleep: false })),
            api.settings().catch(() => ({})),
            api.discoveredDevices().catch(() => ({ device: [] })),
        ]);

        canDeepSleep = sleep.canDeepSleep;
        if (settings) mergeSettings(settings);
        discoveredDevices = devices.device || [];
    });

    function mergeSettings(s) {
        if (s.general) Object.assign(form.general, s.general);
        if (s.wifi) Object.assign(form.wifi, s.wifi);
        if (s.mobile) Object.assign(form.mobile, s.mobile);
        if (s.obd2) Object.assign(form.obd2, s.obd2);
        if (s.mqtt) Object.assign(form.mqtt, s.mqtt);
        form = { ...form };
    }

    function isNetworkModeAllowed() {
        return configuration && (configuration.deviceType in DEVICE_WITH_NETWORK_MODE);
    }

    function getNetworkModes() {
        if (!configuration) return [];
        const allowed = DEVICE_WITH_NETWORK_MODE[configuration.deviceType] || [];
        return Object.entries(NetworkMode)
            .filter(([, v]) => allowed.includes(v))
            .map(([k, v]) => ({ key: k, value: v }));
    }

    function getOBDProtocols() {
        return Object.entries(OBD2Protocol).map(([k, v]) => ({
            key: k.replaceAll('_', ' '), value: v,
        }));
    }

    function getMQTTIdentifierTypes() {
        return Object.entries(MQTTIdentifierType)
            .filter(([k]) => isNaN(parseInt(k)))
            .map(([k, v]) => ({ key: k, value: v }));
    }

    function getMQTTProtocols() {
        return Object.entries(MQTTProtocol)
            .filter(([k]) => isNaN(parseInt(k)))
            .map(([k, v]) => ({ key: k, value: v }));
    }

    function onDeviceNameInput(e) {
        const q = e.target.value.toLowerCase();
        typeaheadItems = (discoveredDevices || [])
            .filter(d => d.name.toLowerCase().includes(q) || d.mac.toLowerCase().includes(q))
            .slice(0, 10);
        showTypeahead = typeaheadItems.length > 0;
    }

    function onDeviceNameFocus() {
        typeaheadItems = (discoveredDevices || []).slice(0, 10);
        showTypeahead = typeaheadItems.length > 0;
    }

    function onDeviceNameBlur() {
        setTimeout(() => { showTypeahead = false; }, 150);
    }

    function selectDevice(device) {
        form.obd2.name = device.name;
        form.obd2.mac = device.mac;
        showTypeahead = false;
        form = { ...form };
    }

    function validate() {
        const e = {};
        if (form.wifi.password && form.wifi.password.length > 0 && form.wifi.password.length < 8) {
            e['wifi.password'] = 'Min 8 chars';
        }
        if (form.mobile.pin && !/^[0-9]{4}$/.test(form.mobile.pin)) {
            e['mobile.pin'] = 'Must be 4 digits';
        }
        if (!form.mobile.apn) {
            e['mobile.apn'] = 'Required';
        }
        if (form.obd2.mac && !/^([0-9A-Fa-f]{2}[:-]){5}([0-9A-Fa-f]{2})$/.test(form.obd2.mac)) {
            e['obd2.mac'] = 'Invalid MAC address';
        }
        if (!form.mqtt.hostname) {
            e['mqtt.hostname'] = 'Required';
        }
        if (form.mqtt.port < 1 || form.mqtt.port > 65384) {
            e['mqtt.port'] = 'Invalid port';
        }
        errors = e;
        return Object.keys(e).length === 0;
    }

    async function onSubmit(e) {
        e.preventDefault();
        if (!validate()) return;

        const data = {
            ...form,
            mqtt: {
                ...form.mqtt,
                dataInterval: parseInt(form.mqtt.dataInterval),
                diagnosticInterval: parseInt(form.mqtt.diagnosticInterval),
                discoveryInterval: parseInt(form.mqtt.discoveryInterval),
                locationInterval: parseInt(form.mqtt.locationInterval),
            },
        };

        try {
            await api.updateSettings(stripEmptyProps(data));
            showToast({ text: 'Settings updated successfully.', classname: 'bg-success text-light', delay: 10000 });
        } catch (err) {
            showToast({ text: err.message, classname: 'bg-danger text-light', delay: 10000 });
        }
    }

    function generateDownload() {
        const data = {
            ...form,
            mqtt: {
                ...form.mqtt,
                dataInterval: parseInt(form.mqtt.dataInterval),
                diagnosticInterval: parseInt(form.mqtt.diagnosticInterval),
                discoveryInterval: parseInt(form.mqtt.discoveryInterval),
                locationInterval: parseInt(form.mqtt.locationInterval),
            },
        };
        downloadHref = 'data:text/json;charset=UTF-8,' + encodeURIComponent(JSON.stringify(stripEmptyProps(data)));
    }

    function onFileChange(e) {
        const file = e.target.files[0];
        if (!file) return;
        const reader = new FileReader();
        reader.onload = () => {
            const json = JSON.parse(reader.result);
            if (json) mergeSettings(json);
        };
        reader.readAsText(file);
    }
</script>

<div id="settings">
    <div class="d-flex my-2 justify-content-end">
        <div class="btn-group">
            <a class="btn btn-primary" href={downloadHref} download="settings.json"
               on:click={generateDownload}>&#8675; Download</a>
            <div class="btn btn-secondary p-0">
                <label for="settings-upload" class="d-inline-block py-1 px-2">&#8673; Upload</label>
                <input type="file" id="settings-upload" accept="application/json"
                       on:change={onFileChange} hidden>
            </div>
        </div>
    </div>

    <form novalidate on:submit={onSubmit}>
        {#if canDeepSleep}
            <fieldset class="mt-0">
                <legend>General</legend>
                <div class="row mb-2">
                    <label for="sleepTimeout" class="col-sm-2 control-label">Auto sleep timeout (sec)</label>
                    <div class="col-sm-10">
                        <input type="number" id="sleepTimeout" class="form-control"
                               class:is-invalid={errors['general.sleepTimeout']}
                               bind:value={form.general.sleepTimeout}
                               placeholder="Auto shutdown timeout" autocapitalize="off" autocorrect="off">
                    </div>
                </div>
                <div class="row mb-2">
                    <label for="sleepDuration" class="col-sm-2 control-label">Sleep duration (sec)</label>
                    <div class="col-sm-10">
                        <input type="number" id="sleepDuration" class="form-control"
                               class:is-invalid={errors['general.sleepDuration']}
                               bind:value={form.general.sleepDuration}
                               placeholder="Sleep duration" autocapitalize="off" autocorrect="off">
                    </div>
                </div>
            </fieldset>
        {/if}

        <fieldset class:mt-0={!canDeepSleep}>
            <legend>WiFi Access Point</legend>
            <div class="row mb-2">
                <label for="ssid" class="col-sm-2 control-label">SSID</label>
                <div class="col-sm-10">
                    <input type="text" id="ssid" class="form-control"
                           class:is-invalid={errors['wifi.ssid']}
                           bind:value={form.wifi.ssid}
                           placeholder="SSID" autocapitalize="off" autocorrect="off">
                </div>
            </div>
            <div class="row mb-2">
                <label for="wifiPass" class="col-sm-2 control-label">Password</label>
                <div class="col-sm-10">
                    <input type="password" id="wifiPass" class="form-control"
                           class:is-invalid={errors['wifi.password']}
                           bind:value={form.wifi.password}
                           placeholder="Password" autocapitalize="off" autocorrect="off">
                </div>
            </div>
        </fieldset>

        <fieldset>
            <legend>Mobile</legend>
            {#if isNetworkModeAllowed()}
                <div class="row mb-2">
                    <label for="networkMode" class="col-sm-2 col-form-label">Network Mode</label>
                    <div class="col-sm-10">
                        <select id="networkMode" class="form-control form-select"
                                bind:value={form.mobile.networkMode}
                                class:is-invalid={errors['mobile.networkMode']}>
                            {#each getNetworkModes() as mode}
                                <option value={mode.value}>{mode.key}</option>
                            {/each}
                        </select>
                    </div>
                </div>
            {/if}
            <div class="row mb-2">
                <label for="pin" class="col-sm-2 control-label">Sim PIN</label>
                <div class="col-sm-10">
                    <input type="text" id="pin" class="form-control"
                           class:is-invalid={errors['mobile.pin']}
                           bind:value={form.mobile.pin}
                           placeholder="PIN" autocapitalize="off" autocorrect="off">
                </div>
            </div>
            <div class="row mb-2">
                <label for="apn" class="col-sm-2 control-label">Access Point Name</label>
                <div class="col-sm-10">
                    <input type="text" id="apn" class="form-control"
                           class:is-invalid={errors['mobile.apn']}
                           bind:value={form.mobile.apn}
                           placeholder="APN" autocapitalize="off" autocorrect="off">
                </div>
            </div>
            <div class="row mb-2">
                <label for="mobileUser" class="col-sm-2 control-label">Username</label>
                <div class="col-sm-10">
                    <input type="text" id="mobileUser" class="form-control"
                           bind:value={form.mobile.username}
                           placeholder="Username" autocapitalize="off" autocorrect="off">
                </div>
            </div>
            <div class="row mb-2">
                <label for="mobilePass" class="col-sm-2 control-label">Password</label>
                <div class="col-sm-10">
                    <input type="password" id="mobilePass" class="form-control"
                           bind:value={form.mobile.password}
                           placeholder="Password" autocapitalize="off" autocorrect="off">
                </div>
            </div>
        </fieldset>

        <fieldset>
            <legend>OBD2/ELM 327 Device</legend>
            <div class="row mb-2">
                <div class="offset-sm-2 col-sm-10">
                    <div class="form-check">
                        <input type="checkbox" id="obd2Disabled" class="form-check-input"
                               bind:checked={form.obd2.disable}>
                        <label for="obd2Disabled" class="form-check-label">disable OBD connection</label>
                    </div>
                </div>
            </div>
            <div class="row mb-2">
                <label for="obd2Name" class="col-sm-2 control-label">Name</label>
                <div class="col-sm-10" style="position: relative;">
                    <input type="text" id="obd2Name" class="form-control"
                           value={form.obd2.name}
                           on:input={e => { form.obd2.name = e.target.value; onDeviceNameInput(e); }}
                           on:focus={onDeviceNameFocus}
                           on:blur={onDeviceNameBlur}
                           placeholder="OBDII" autocapitalize="off" autocorrect="off">
                    {#if showTypeahead}
                        <div class="typeahead-dropdown">
                            {#each typeaheadItems as device}
                                <!-- svelte-ignore a11y-click-events-have-key-events -->
                                <!-- svelte-ignore a11y-no-static-element-interactions -->
                                <div class="dropdown-item" on:mousedown={() => selectDevice(device)}>
                                    {device.name} ({device.mac})
                                </div>
                            {/each}
                        </div>
                    {/if}
                </div>
            </div>
            <div class="row mb-2">
                <label for="obd2Mac" class="col-sm-2 control-label">MAC Address</label>
                <div class="col-sm-10">
                    <input type="text" id="obd2Mac" class="form-control"
                           class:is-invalid={errors['obd2.mac']}
                           bind:value={form.obd2.mac}
                           placeholder="11:22:33:44:af:fe" autocapitalize="off" autocorrect="off">
                </div>
            </div>
            <div class="row mb-2">
                <label for="protocol" class="col-sm-2 col-form-label">Protocol</label>
                <div class="col-sm-10">
                    <select id="protocol" class="form-control form-select"
                            bind:value={form.obd2.protocol}>
                        {#each getOBDProtocols() as proto}
                            <option value={proto.value}>{proto.key}</option>
                        {/each}
                    </select>
                </div>
            </div>
            <div class="offset-sm-2 col-sm-10">
                <div class="d-flex justify-content-between">
                    <div class="d-flex">
                        <div class="form-check form-check-inline">
                            <input type="checkbox" id="checkPIDSupport" class="form-check-input"
                                   bind:checked={form.obd2.checkPIDSupport}>
                            <label for="checkPIDSupport" class="form-check-label">check if PID is supported</label>
                        </div>
                        <div class="form-check form-check-inline">
                            <input type="checkbox" id="specifyNumResponses" class="form-check-input"
                                   bind:checked={form.obd2.specifyNumResponses}>
                            <label for="specifyNumResponses" class="form-check-label">Specify number of responses</label>
                        </div>
                    </div>
                    <div class="form-check">
                        <input type="checkbox" id="debug" class="form-check-input"
                               bind:checked={form.obd2.debug}>
                        <label for="debug" class="form-check-label">Debug Mode</label>
                    </div>
                </div>
            </div>
        </fieldset>

        <fieldset>
            <legend>MQTT Broker</legend>
            <div class="row mb-2">
                <label for="mqttIdType" class="col-sm-2 control-label">Identifier Type</label>
                <div class="col-sm-10">
                    <select id="mqttIdType" class="form-control form-select"
                            bind:value={form.mqtt.idType}>
                        {#each getMQTTIdentifierTypes() as type}
                            <option value={type.value}>{type.key}</option>
                        {/each}
                    </select>
                </div>
            </div>
            {#if form.mqtt.idType == 2}
                <div class="row mb-2">
                    <label for="idSuffix" class="col-sm-2 control-label">Identifier Suffix</label>
                    <div class="col-sm-10">
                        <input type="text" id="idSuffix" class="form-control"
                               class:is-invalid={errors['mqtt.idSuffix']}
                               bind:value={form.mqtt.idSuffix}
                               placeholder="Identifier Suffix" autocapitalize="off" autocorrect="off">
                    </div>
                </div>
            {/if}
            <div class="row mb-2">
                <label for="hostname" class="col-sm-2 control-label">Protocol/Hostname/Port</label>
                <div class="col-sm-2 pe-md-1">
                    <select id="mqttProtocol" class="form-control form-select"
                            bind:value={form.mqtt.protocol}>
                        {#each getMQTTProtocols() as proto}
                            <option value={proto.value}>{proto.key}</option>
                        {/each}
                    </select>
                </div>
                <div class="col-sm-6 ps-md-1 pe-md-1">
                    <input type="text" id="hostname" class="form-control"
                           class:is-invalid={errors['mqtt.hostname']}
                           bind:value={form.mqtt.hostname}
                           placeholder="Hostname" autocapitalize="off" autocorrect="off">
                </div>
                <div class="col-sm-2 ps-md-1">
                    <input type="number" id="port" class="form-control"
                           class:is-invalid={errors['mqtt.port']}
                           bind:value={form.mqtt.port} placeholder="Port">
                </div>
            </div>
            <div class="row mb-2">
                <div class="offset-sm-2 col-sm-10">
                    <div class="form-check">
                        <input type="checkbox" id="secure" class="form-check-input"
                               bind:checked={form.mqtt.secure}>
                        <label for="secure" class="form-check-label">use TLS/SSL</label>
                    </div>
                </div>
            </div>
            <div class="row mb-2">
                <label for="mqttUser" class="col-sm-2 control-label">Username</label>
                <div class="col-sm-10">
                    <input type="text" id="mqttUser" class="form-control"
                           bind:value={form.mqtt.username}
                           placeholder="Username" autocapitalize="off" autocorrect="off">
                </div>
            </div>
            <div class="row mb-2">
                <label for="mqttPass" class="col-sm-2 control-label">Password</label>
                <div class="col-sm-10">
                    <input type="password" id="mqttPass" class="form-control"
                           bind:value={form.mqtt.password}
                           placeholder="Password" autocapitalize="off" autocorrect="off">
                </div>
            </div>
            <div class="row mb-2">
                <label for="allowOffline" class="col-sm-2 control-label">Offline behaviour</label>
                <div class="col-sm-10">
                    <div class="form-check">
                        <input type="checkbox" id="allowOffline" class="form-check-input"
                               bind:checked={form.mqtt.allowOffline}>
                        <label for="allowOffline" class="form-check-label">Allow offline</label>
                    </div>
                </div>
            </div>
            <fieldset class="no-space">
                <legend>Send Interval</legend>
                <div class="row mb-2">
                    <label for="discoveryInterval" class="col-sm-2 col-form-label">Resend Discovery</label>
                    <div class="col-sm-10">
                        <select id="discoveryInterval" class="form-control form-select"
                                bind:value={form.mqtt.discoveryInterval}>
                            {#each discoveryIntervals as interval}
                                <option value={interval}>{interval}&nbsp;sec</option>
                            {/each}
                        </select>
                    </div>
                </div>
                <div class="row mb-2">
                    <label for="dataInterval" class="col-sm-2 col-form-label">Data</label>
                    <div class="col-sm-10">
                        <select id="dataInterval" class="form-control form-select"
                                bind:value={form.mqtt.dataInterval}>
                            {#each dataIntervals as interval}
                                <option value={interval}>{interval}&nbsp;sec</option>
                            {/each}
                        </select>
                    </div>
                </div>
                <div class="row mb-2">
                    <label for="diagnosticInterval" class="col-sm-2 col-form-label">Diagnostic Data</label>
                    <div class="col-sm-10">
                        <select id="diagnosticInterval" class="form-control form-select"
                                bind:value={form.mqtt.diagnosticInterval}>
                            {#each diagnosticIntervals as interval}
                                <option value={interval}>{interval}&nbsp;sec</option>
                            {/each}
                        </select>
                    </div>
                </div>
                <div class="row mb-2">
                    <label for="locationInterval" class="col-sm-2 col-form-label">GSM/GPS Position</label>
                    <div class="col-sm-10">
                        <select id="locationInterval" class="form-control form-select"
                                bind:value={form.mqtt.locationInterval}>
                            {#each locationIntervals as interval}
                                <option value={interval}>{interval}&nbsp;sec</option>
                            {/each}
                        </select>
                    </div>
                </div>
            </fieldset>
        </fieldset>

        <div class="d-flex justify-content-end mb-2">
            <input type="submit" class="btn btn-primary me-2" value="Save"
                   disabled={Object.keys(errors).length > 0}>
        </div>
    </form>
</div>
