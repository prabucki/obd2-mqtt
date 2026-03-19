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
        OBDStateType, OBDResponseFormat, ValueTypes, DeviceClasses,
        ReadFunctions, ValueFormatFunctions, BuildInExpressionVars,
        BuildInExpressionFuncs, stripEmptyProps,
    } from '../lib/definitions.js';

    let states = [];
    let downloadHref = '';

    onMount(async () => {
        const data = await api.states().catch(() => null);
        if (data && data.length > 0) {
            states = data.map(s => createState(s));
        } else {
            states = [createState()];
        }
    });

    function createState(data = {}) {
        return {
            type: data.type ?? 0,
            valueType: data.valueType ?? null,
            enabled: data.enabled ?? true,
            visible: data.visible ?? true,
            interval: data.interval ?? 1000,
            name: data.name ?? '',
            description: data.description ?? '',
            icon: data.icon ?? '',
            unit: data.unit ?? '',
            deviceClass: data.deviceClass ?? '',
            measurement: data.measurement ?? false,
            diagnostic: data.diagnostic ?? false,
            expr: data.expr ?? '',
            readFunc: data.readFunc ?? '',
            pid: {
                service: data.pid?.service ?? 0,
                pid: data.pid?.pid ?? 0,
                header: data.pid?.header ?? 0,
                numResponses: data.pid?.numResponses ?? 0,
                numExpectedBytes: data.pid?.numExpectedBytes ?? 0,
                responseFormat: data.pid?.responseFormat ?? 0,
                scaleFactor: data.pid?.scaleFactor ?? '',
                bias: data.pid?.bias ?? 0,
            },
            value: {
                format: data.value?.format ?? '',
                func: data.value?.func ?? '',
                expr: data.value?.expr ?? '',
            },
            // UI control flags
            _pidDisabled: !!(data.readFunc && data.readFunc.length > 0),
            _valueFmtDisabled: !!(data.value?.func && data.value.func.length > 0),
            _hexService: false,
            _hexPid: false,
            _hexHeader: false,
        };
    }

    function addState(index) {
        states = [...states.slice(0, index + 1), createState(), ...states.slice(index + 1)];
        setTimeout(() => {
            document.getElementById(`state-${index + 1}`)?.scrollIntoView({ behavior: 'smooth' });
        });
    }

    function removeState(index) {
        if (states.length > 1) {
            states = states.filter((_, i) => i !== index);
        }
    }

    function onReadFuncChange(i) {
        states[i]._pidDisabled = states[i].readFunc.length > 0;
        states = states;
    }

    function onValueFuncChange(i) {
        states[i]._valueFmtDisabled = states[i].value.func.length > 0;
        states = states;
    }

    function toggleHex(i, field) {
        states[i]['_hex' + field] = !states[i]['_hex' + field];
        states = states;
    }

    function onHexInput(e, i, field) {
        const val = parseInt(e.target.value, 16);
        if (!isNaN(val)) {
            states[i].pid[field] = val;
            states = states;
        }
    }

    function getTypes() {
        return [{ key: 'READ', value: 0 }, { key: 'CALC', value: 1 }];
    }

    function getResponseFormats() {
        return Object.entries(OBDResponseFormat)
            .filter(([k]) => isNaN(parseInt(k)))
            .map(([k, v]) => ({ key: k, value: v }));
    }

    function getValueTypes() {
        return Object.entries(ValueTypes).map(([k, v]) => ({ key: k, value: v }));
    }

    function getDeviceClassUnits(name) {
        if (!name) return [];
        return DeviceClasses.find(dc => dc.name === name)?.units || [];
    }

    // Expression validator (ported from Angular)
    function validateExpr(value, allStates = [], allowedVars = [], allowedFuncs = []) {
        if (!value) return null;

        const buildInFuncs = [
            'sin', 'cos', 'tan', 'asin', 'acos', 'atan', 'sinh', 'cosh', 'tanh', 'asinh',
            'acosh', 'atanh', 'ln', 'log', 'exp', 'sqrt', 'sqr', 'round', 'floor',
            'min', 'max', 'shl', 'shr',
        ];
        const varReg = /\$([^\s),$]+)/g;
        const funcReg = /([a-zA-Z0-9_-]+)\([^)]+\)/g;

        const enabledNames = allStates.filter(s => s.enabled).map(s => s.name);
        const allVars = [...allowedVars, ...enabledNames];
        const allFuncsAll = [...buildInFuncs, ...allowedFuncs];

        let invalidVars = null;
        let invalidVarExtension = null;
        let invalidFuncs = null;

        const vm = value.match(varReg);
        if (vm) {
            const extractName = s => {
                const i1 = s.indexOf('$'), i2 = s.indexOf('.');
                return i1 !== -1 ? (i2 !== -1 ? s.substring(i1 + 1, i2) : s.substring(i1 + 1)) : s;
            };
            const invalid = vm.map(extractName)
                .filter(n => !allVars.some(v => v.toLowerCase() === n.toLowerCase()));
            if (invalid.length) invalidVars = invalid;

            const ap = ['pu', 'lu', 'ov'];
            const invExt = vm.filter(m => {
                const idx = m.indexOf('.');
                if (idx !== -1) {
                    const p = m.substring(idx + 1);
                    return !p.match(/b\d+(:\d+)?/) && !ap.includes(p.toLowerCase());
                }
                return false;
            });
            if (invExt.length) invalidVarExtension = invExt;
        }

        const fm = value.match(funcReg);
        if (fm) {
            const extractFunc = s => { const i = s.indexOf('('); return i !== -1 ? s.substring(0, i) : s; };
            const invalid = fm.map(extractFunc)
                .filter(n => !allFuncsAll.some(f => f.toLowerCase() === n.toLowerCase()));
            if (invalid.length) invalidFuncs = invalid;
        }

        if (invalidVars || invalidVarExtension || invalidFuncs) {
            return { invalidVars, invalidVarExtension, invalidFuncs };
        }
        return null;
    }

    function isFormValid() {
        return states.every(s => {
            if (!s.name || !s.description || s.valueType === null) return false;
            if (parseInt(s.type) === OBDStateType.CALC && !s.expr) return false;
            if (s.expr && validateExpr(s.expr, states, BuildInExpressionVars, BuildInExpressionFuncs)) return false;
            if (s.value.expr && validateExpr(s.value.expr, [], ['value'])) return false;
            return true;
        });
    }

    function toSaveData(s) {
        const { _pidDisabled, _valueFmtDisabled, _hexService, _hexPid, _hexHeader, ...rest } = s;
        if (_pidDisabled) {
            const { pid, ...withoutPid } = rest;
            return withoutPid;
        }
        if (_valueFmtDisabled) {
            return { ...rest, value: { func: rest.value.func } };
        }
        return rest;
    }

    async function onSubmit(e) {
        e.preventDefault();
        if (!isFormValid()) return;

        try {
            await api.updateStates(stripEmptyProps(states.map(toSaveData)));
            showToast({ text: 'States updated successfully.', classname: 'bg-success text-light', delay: 10000 });
        } catch (err) {
            showToast({ text: err.message, classname: 'bg-danger text-light', delay: 10000 });
        }
    }

    function generateDownload() {
        const data = states.map(toSaveData);
        downloadHref = 'data:text/json;charset=UTF-8,' + encodeURIComponent(JSON.stringify(stripEmptyProps(data)));
    }

    function onFileChange(e) {
        const file = e.target.files[0];
        if (!file) return;
        const reader = new FileReader();
        reader.onload = () => {
            const json = JSON.parse(reader.result);
            if (Array.isArray(json)) {
                states = json.map(s => createState(s));
            }
        };
        reader.readAsText(file);
    }
</script>

<div id="states">
    <div class="d-flex my-2 justify-content-end">
        <div class="btn-group">
            <a class="btn btn-primary" href={downloadHref} download="states.json"
               on:click={generateDownload}>&#8675; Download</a>
            <div class="btn btn-secondary p-0">
                <label for="states-upload" class="d-inline-block py-1 px-2">&#8673; Upload</label>
                <input type="file" id="states-upload" accept="application/json"
                       on:change={onFileChange} hidden>
            </div>
        </div>
    </div>

    <form novalidate on:submit={onSubmit}>
        {#each states as state, i}
            <fieldset id="state-{i}" class="mt-0 pt-3">
                <div class="row">
                    <div class="col-sm-10 pe-md-0">
                        <div class="row mb-2">
                            <label for="type-{i}" class="col-sm-2 col-form-label">Type</label>
                            <div class="col-sm-10">
                                <select class="form-control form-select" id="type-{i}"
                                        bind:value={state.type}>
                                    {#each getTypes() as type}
                                        <option value={type.value}>{type.key}</option>
                                    {/each}
                                </select>
                            </div>
                        </div>
                        <div class="row mb-2">
                            <label for="valueType-{i}" class="col-sm-2 col-form-label">Value Type</label>
                            <div class="col-sm-10">
                                <select class="form-control form-select" id="valueType-{i}"
                                        bind:value={state.valueType}
                                        class:is-invalid={!state.valueType}>
                                    <option value={null}>-- select --</option>
                                    {#each getValueTypes() as type}
                                        <option value={type.value}>{type.key}</option>
                                    {/each}
                                </select>
                            </div>
                        </div>
                        <div class="offset-sm-2 col-sm-10 ps-1 pb-1">
                            <div class="form-check form-check-inline">
                                <input type="checkbox" id="enabled-{i}" class="form-check-input"
                                       bind:checked={state.enabled}>
                                <label for="enabled-{i}" class="form-check-label">enabled</label>
                            </div>
                            <div class="form-check form-check-inline">
                                <input type="checkbox" id="visible-{i}" class="form-check-input"
                                       bind:checked={state.visible}>
                                <label for="visible-{i}" class="form-check-label">visible</label>
                            </div>
                            <div class="form-check form-check-inline">
                                <input type="checkbox" id="measurement-{i}" class="form-check-input"
                                       bind:checked={state.measurement}>
                                <label for="measurement-{i}" class="form-check-label">Measurement</label>
                            </div>
                            <div class="form-check form-check-inline">
                                <input type="checkbox" id="diagnostic-{i}" class="form-check-input"
                                       bind:checked={state.diagnostic}>
                                <label for="diagnostic-{i}" class="form-check-label">Diagnostic</label>
                            </div>
                        </div>
                        <div class="row mb-2">
                            <label for="interval-{i}" class="col-sm-2 control-label">Interval</label>
                            <div class="col-sm-10">
                                <input type="number" id="interval-{i}" class="form-control"
                                       bind:value={state.interval}
                                       placeholder="Interval" autocapitalize="off" autocorrect="off">
                            </div>
                        </div>
                        <div class="row mb-2">
                            <label for="name-{i}" class="col-sm-2 control-label">Name</label>
                            <div class="col-sm-10">
                                <input type="text" id="name-{i}" class="form-control"
                                       class:is-invalid={!state.name}
                                       bind:value={state.name}
                                       placeholder="Name" autocapitalize="off" autocorrect="off">
                            </div>
                        </div>
                        <div class="row mb-2">
                            <label for="description-{i}" class="col-sm-2 control-label">Description</label>
                            <div class="col-sm-10">
                                <input type="text" id="description-{i}" class="form-control"
                                       class:is-invalid={!state.description}
                                       bind:value={state.description}
                                       placeholder="Description" autocapitalize="off" autocorrect="off">
                            </div>
                        </div>
                        <div class="row mb-2">
                            <label for="icon-{i}" class="col-sm-2 control-label">Icon</label>
                            <div class="col-sm-10">
                                <input type="text" id="icon-{i}" class="form-control"
                                       bind:value={state.icon}
                                       placeholder="Icon" autocapitalize="off" autocorrect="off">
                            </div>
                        </div>
                        <div class="row mb-2">
                            <label for="deviceClass-{i}" class="col-sm-2 col-form-label">
                                Sensor Device Class / Unit
                            </label>
                            <div class="col-sm-5 pe-md-1">
                                <select class="form-control form-select" id="deviceClass-{i}"
                                        bind:value={state.deviceClass}
                                        on:change={() => { state.unit = ''; states = states; }}>
                                    <option value="">none</option>
                                    {#each DeviceClasses as dc}
                                        <option value={dc.name}>{dc.description}</option>
                                    {/each}
                                </select>
                            </div>
                            <div class="col-sm-5 ps-md-1">
                                {#if getDeviceClassUnits(state.deviceClass).length > 0}
                                    <select class="form-control form-select" id="unit-{i}"
                                            bind:value={state.unit}>
                                        <option value="">none</option>
                                        {#each getDeviceClassUnits(state.deviceClass) as unit}
                                            <option value={unit}>{unit}</option>
                                        {/each}
                                    </select>
                                {:else}
                                    <input type="text" id="unit-{i}" class="form-control"
                                           bind:value={state.unit}
                                           placeholder="Unit" autocapitalize="off" autocorrect="off">
                                {/if}
                            </div>
                        </div>

                        <!-- READ type: show PID fields -->
                        {#if parseInt(state.type) === OBDStateType.READ}
                            <div class="row mb-2">
                                <label for="readFunc-{i}" class="col-sm-2 col-form-label">Read Function</label>
                                <div class="col-sm-10">
                                    <select class="form-control form-select" id="readFunc-{i}"
                                            bind:value={state.readFunc}
                                            on:change={() => onReadFuncChange(i)}>
                                        <option value="">none</option>
                                        {#each ReadFunctions as func}
                                            <option value={func.name}>{func.description}</option>
                                        {/each}
                                    </select>
                                </div>
                            </div>

                            {#if !state._pidDisabled}
                                <!-- Service / PID / Header row -->
                                <div class="row mb-2">
                                    <label for="service-{i}" class="col-sm-2 col-form-label">
                                        Service / PID / Header
                                    </label>
                                    <!-- Service -->
                                    <div class="col-sm-3 pe-md-1">
                                        <div class="input-group">
                                            <button class="btn btn-outline-secondary" type="button"
                                                    on:click={() => toggleHex(i, 'Service')}>&#8646;</button>
                                            {#if state._hexService}
                                                <input type="text" id="service-{i}" class="form-control"
                                                       value={state.pid.service.toString(16).toUpperCase()}
                                                       on:input={e => onHexInput(e, i, 'service')}
                                                       placeholder="Service (HEX)">
                                            {:else}
                                                <input type="number" id="service-{i}" class="form-control"
                                                       bind:value={state.pid.service}
                                                       placeholder="Service">
                                            {/if}
                                            <span class="input-group-text">
                                                {state._hexService ? 'HEX' : 'DEC'}
                                            </span>
                                        </div>
                                    </div>
                                    <!-- PID -->
                                    <div class="col-sm-3 ps-md-1 pe-md-1">
                                        <div class="input-group">
                                            <button class="btn btn-outline-secondary" type="button"
                                                    on:click={() => toggleHex(i, 'Pid')}>&#8646;</button>
                                            {#if state._hexPid}
                                                <input type="text" id="pid-{i}" class="form-control"
                                                       value={state.pid.pid.toString(16).toUpperCase()}
                                                       on:input={e => onHexInput(e, i, 'pid')}
                                                       placeholder="PID (HEX)">
                                            {:else}
                                                <input type="number" id="pid-{i}" class="form-control"
                                                       bind:value={state.pid.pid}
                                                       placeholder="PID">
                                            {/if}
                                            <span class="input-group-text">
                                                {state._hexPid ? 'HEX' : 'DEC'}
                                            </span>
                                        </div>
                                    </div>
                                    <!-- Header -->
                                    <div class="col-sm-4 ps-md-1">
                                        <div class="input-group">
                                            <button class="btn btn-outline-secondary" type="button"
                                                    on:click={() => toggleHex(i, 'Header')}>&#8646;</button>
                                            {#if state._hexHeader}
                                                <input type="text" id="header-{i}" class="form-control"
                                                       value={state.pid.header.toString(16).toUpperCase()}
                                                       on:input={e => onHexInput(e, i, 'header')}
                                                       placeholder="Header (HEX)">
                                            {:else}
                                                <input type="number" id="header-{i}" class="form-control"
                                                       bind:value={state.pid.header}
                                                       placeholder="Header">
                                            {/if}
                                            <span class="input-group-text">
                                                {state._hexHeader ? 'HEX' : 'DEC'}
                                            </span>
                                        </div>
                                    </div>
                                </div>

                                <!-- Responses / Expected Bytes / Format row -->
                                <div class="row mb-2">
                                    <label for="numResponses-{i}" class="col-sm-2 col-form-label">
                                        Responses / Expected Bytes / Response Format
                                    </label>
                                    <div class="col-sm-3 pe-md-1">
                                        <input type="number" id="numResponses-{i}" class="form-control"
                                               bind:value={state.pid.numResponses}
                                               placeholder="Number of Responses" autocapitalize="off" autocorrect="off">
                                    </div>
                                    <div class="col-sm-3 ps-md-1">
                                        <input type="number" id="numExpectedBytes-{i}" class="form-control"
                                               bind:value={state.pid.numExpectedBytes}
                                               placeholder="Number of expected Bytes" autocapitalize="off" autocorrect="off">
                                    </div>
                                    <div class="col-sm-4 ps-md-1">
                                        <select class="form-control form-select" id="responseFormat-{i}"
                                                bind:value={state.pid.responseFormat}>
                                            {#each getResponseFormats() as fmt}
                                                <option value={fmt.value}>{fmt.key}</option>
                                            {/each}
                                        </select>
                                    </div>
                                </div>

                                <!-- Scale Factor / Bias row -->
                                <div class="row mb-2">
                                    <label for="scaleFactor-{i}" class="col-sm-2 col-form-label">
                                        Scale factor / Bias
                                    </label>
                                    <div class="col-sm-5 pe-md-1">
                                        <input type="text" id="scaleFactor-{i}" class="form-control"
                                               bind:value={state.pid.scaleFactor}
                                               placeholder="Scale Factor" autocapitalize="off" autocorrect="off">
                                    </div>
                                    <div class="col-sm-5 ps-md-1">
                                        <input type="number" id="bias-{i}" class="form-control"
                                               bind:value={state.pid.bias}
                                               placeholder="Bias" autocapitalize="off" autocorrect="off">
                                    </div>
                                </div>
                            {/if}

                        <!-- CALC type: show expression field -->
                        {:else if parseInt(state.type) === OBDStateType.CALC}
                            {@const exprErr = validateExpr(state.expr, states, BuildInExpressionVars, BuildInExpressionFuncs)}
                            <div class="row mb-2">
                                <label for="calc-expr-{i}" class="col-sm-2 control-label">Expression</label>
                                <div class="col-sm-10">
                                    <textarea id="calc-expr-{i}" class="form-control"
                                              class:is-invalid={exprErr || (parseInt(state.type) === OBDStateType.CALC && !state.expr)}
                                              bind:value={state.expr}
                                              placeholder="Expression" autocapitalize="off" autocorrect="off"
                                    ></textarea>
                                    {#if exprErr}
                                        {#if exprErr.invalidVars}
                                            <p class="text-danger mt-1 mb-1">
                                                Invalid variable: {exprErr.invalidVars.join(', ')}
                                            </p>
                                        {/if}
                                        {#if exprErr.invalidVarExtension}
                                            <p class="text-danger mt-1 mb-1">
                                                Invalid variable extension: {exprErr.invalidVarExtension.join(', ')}
                                            </p>
                                        {/if}
                                        {#if exprErr.invalidFuncs}
                                            <p class="text-danger mt-1 mb-1">
                                                Invalid function: {exprErr.invalidFuncs.join(', ')}
                                            </p>
                                        {/if}
                                    {/if}
                                </div>
                            </div>
                        {/if}

                        <!-- Value format section -->
                        <div class="row mb-2">
                            <label for="formatFunc-{i}" class="col-sm-2 col-form-label">Format Function</label>
                            <div class="col-sm-10">
                                <select class="form-control form-select" id="formatFunc-{i}"
                                        bind:value={state.value.func}
                                        on:change={() => onValueFuncChange(i)}>
                                    <option value="">none</option>
                                    {#each ValueFormatFunctions as func}
                                        <option value={func.name}>{func.description}</option>
                                    {/each}
                                </select>
                            </div>
                        </div>
                        {#if !state._valueFmtDisabled}
                            {@const valExprErr = validateExpr(state.value.expr, [], ['value'])}
                            <div class="row mb-2">
                                <label for="valueFormat-{i}" class="col-sm-2 col-form-label">
                                    Format / Format Expression
                                </label>
                                <div class="col-sm-5 pe-md-1">
                                    <input type="text" id="valueFormat-{i}" class="form-control"
                                           bind:value={state.value.format}
                                           placeholder="Value Format" autocapitalize="off" autocorrect="off">
                                </div>
                                <div class="col-sm-5 ps-md-1">
                                    <input type="text" id="val-expr-{i}" class="form-control"
                                           class:is-invalid={!!valExprErr}
                                           bind:value={state.value.expr}
                                           placeholder="Format Expression" autocapitalize="off" autocorrect="off">
                                    {#if valExprErr}
                                        {#if valExprErr.invalidVars}
                                            <p class="text-danger mt-1 mb-1">
                                                Invalid variable: {valExprErr.invalidVars.join(', ')}
                                            </p>
                                        {/if}
                                        {#if valExprErr.invalidVarExtension}
                                            <p class="text-danger mt-1 mb-1">
                                                Invalid variable extension: {valExprErr.invalidVarExtension.join(', ')}
                                            </p>
                                        {/if}
                                        {#if valExprErr.invalidFuncs}
                                            <p class="text-danger mt-1 mb-1">
                                                Invalid function: {valExprErr.invalidFuncs.join(', ')}
                                            </p>
                                        {/if}
                                    {/if}
                                </div>
                            </div>
                        {/if}
                    </div>

                    <!-- Add/Remove buttons -->
                    <div class="col-sm-2 ps-md-2 d-flex d-sm-block justify-content-end">
                        <div class="btn-group">
                            <button class="btn btn-primary" type="button"
                                    on:click={() => addState(i)}>&#x271A;</button>
                            <button class="btn btn-secondary" type="button"
                                    on:click={() => removeState(i)}
                                    disabled={states.length === 1}>&#x2715;</button>
                        </div>
                    </div>
                </div>
            </fieldset>
        {/each}

        <div class="d-flex justify-content-end mb-2">
            <input type="submit" class="btn btn-primary me-2" value="Save"
                   disabled={!isFormValid()}>
        </div>
    </form>
</div>
