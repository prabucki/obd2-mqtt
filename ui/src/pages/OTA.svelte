<!--
  This program is free software; you can use it, redistribute it
  and / or modify it under the terms of the GNU General Public License
  (GPL) as published by the Free Software Foundation; either version 3
  of the License or (at your option) any later version.
-->
<script>
    import * as api from '../lib/api.js';

    const OTAMode = { FIRMWARE: 'fw', LITTLE_FS: 'fs' };

    let mode = OTAMode.FIRMWARE;
    let queue = [];
    let uploadEnabled = false;

    function getModes() {
        return [
            { key: 'FIRMWARE', value: OTAMode.FIRMWARE },
            { key: 'LITTLE FS', value: OTAMode.LITTLE_FS },
        ];
    }

    function onDragOver(e) {
        e.preventDefault();
    }

    async function onDrop(e) {
        e.preventDefault();
        if (e.dataTransfer.items) {
            const files = await getFilesFromItems(e.dataTransfer.items);
            addFiles(files);
        } else {
            addFiles([...e.dataTransfer.files]);
        }
    }

    function onFileInput(e) {
        addFiles([...e.target.files]);
        e.target.value = '';
    }

    function addFiles(files) {
        files.forEach(f => {
            const isFirmware = f.name.toLowerCase().includes('firmware');
            const isLittlefs = f.name.toLowerCase().includes('littlefs');

            if (files.length > 1 && !isFirmware && !isLittlefs) return;

            const item = {
                file: f,
                mode: files.length === 1 ? null : isFirmware ? OTAMode.FIRMWARE : OTAMode.LITTLE_FS,
                progress: 0,
                complete: false,
                processing: false,
                error: false,
                errorMsg: '',
            };
            queue = [...queue, item];
        });

        uploadEnabled = queue.length > 0;
        if (queue.length === 1) {
            const f = queue[0].file;
            mode = f.name.toLowerCase().includes('firmware') ? OTAMode.FIRMWARE : OTAMode.LITTLE_FS;
        }
    }

    async function getFilesFromItems(items) {
        const files = [];
        const traverse = (item, path = '') => new Promise(resolve => {
            if (item.isFile) {
                item.file(f => {
                    f.filepath = path + f.name;
                    files.push(f);
                    resolve();
                });
            } else if (item.isDirectory) {
                const reader = item.createReader();
                reader.readEntries(entries => {
                    Promise.all(entries.map(e => traverse(e, path + item.name + '/'))).then(resolve);
                });
            } else {
                resolve();
            }
        });
        await Promise.all([...items].map(i => traverse(i.webkitGetAsEntry ? i.webkitGetAsEntry() : i)));
        return files;
    }

    function onUploadClick() {
        uploadEnabled = false;
        processQueue();
    }

    async function processQueue() {
        const waiting = queue.filter(i => !i.complete && !i.processing && !i.error);
        if (!waiting.length) return;

        const item = waiting[0];
        item.processing = true;
        queue = queue;

        try {
            await api.otaStart(item.mode || mode);
            await api.otaUpload(item.file, p => {
                item.progress = p;
                queue = queue;
            });
            item.processing = false;
            item.complete = true;
            queue = queue;
        } catch (err) {
            item.processing = false;
            item.complete = true;
            item.error = true;
            item.errorMsg = err.message || 'Upload failed';
            queue = queue;
        }

        processQueue();
    }

    function progressColor(item) {
        if (!item.complete) return 'var(--ui-info)';
        return item.error ? 'var(--ui-danger)' : 'var(--ui-success)';
    }
</script>

<div id="ota">
    <p>
        Download the latest <a href="https://github.com/adlerre/obd2-mqtt/releases">release</a> for your device.
    </p>
    <p>
        Extract and upload <i>firmware.bin</i> and/or <i>littlefs.bin</i>, or move the entire folder
        to the drag and drop zone.
    </p>
    <p>
        <strong class="text-danger">Do not reload this page or switch to another page while the
            update is in progress!</strong>
    </p>

    <form>
        {#if queue.length <= 1}
            <div class="row mb-2">
                <label for="type" class="col-sm-2 col-form-label">Upload type</label>
                <div class="col-sm-10">
                    <select class="form-control form-select" id="type" bind:value={mode}>
                        {#each getModes() as m}
                            <option value={m.value}>{m.key}</option>
                        {/each}
                    </select>
                </div>
            </div>
        {/if}

        <div class="row mb-2">
            <div class="col-sm-12">
                <!-- svelte-ignore a11y-no-static-element-interactions -->
                <div class="file-drop-zone" on:dragover={onDragOver} on:drop={onDrop}>
                    <div>
                        <label for="file" class="m-0">Select or drop file/folder</label>
                        <input type="file" id="file" name="file" multiple accept=".bin"
                               on:change={onFileInput} hidden>
                    </div>
                </div>
            </div>
        </div>

        {#if queue.length > 0}
            <ul class="file-queue list-group mb-2">
                {#each queue as item}
                    <li class="list-group-item d-inline-flex flex-row justify-content-between p-2"
                        class:list-group-item-danger={item.error}>
                        <span class="text-truncate me-1">
                            {item.file.filepath || item.file.name}
                        </span>
                        {#if item.errorMsg}
                            <span class="text-danger">{item.errorMsg}</span>
                        {/if}
                        <div class="d-inline-flex flex-row w-25">
                            {#if item.progress > 0}
                                <div class="w-100 mt-auto mb-auto">
                                    <div class="progress">
                                        <div class="progress-bar progress-bar-striped"
                                             class:progress-bar-animated={item.processing}
                                             style="width: {item.progress}%; background-color: {progressColor(item)};">
                                            {item.progress}%
                                        </div>
                                    </div>
                                </div>
                            {/if}
                        </div>
                    </li>
                {/each}
            </ul>
        {/if}

        <div class="d-flex justify-content-end mb-2">
            <input type="submit" class="btn btn-primary" value="Upload"
                   disabled={!uploadEnabled}
                   on:click|preventDefault={onUploadClick}>
        </div>
    </form>
</div>
