<!--
  This program is free software; you can use it, redistribute it
  and / or modify it under the terms of the GNU General Public License
  (GPL) as published by the Free Software Foundation; either version 3
  of the License or (at your option) any later version.
-->
<script>
    import { toasts } from '../lib/toast.js';
</script>

<div class="toast-container" style="position: fixed; top: 0.75rem; right: 0.75rem; z-index: 1200;">
    {#each $toasts as toast (toast.id)}
        <div class="toast {toast.classname}" role="alert" aria-live="assertive" aria-atomic="true">
            <div class="toast-body">
                {toast.text}
            </div>
        </div>
    {/each}
</div>
