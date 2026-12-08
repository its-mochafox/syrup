<script>
    import { params, paramInfo } from "../lib/stores.js";
    import { send } from "../lib/bridge.js";

    export let id;
    export let label = null;

    $: info = $paramInfo[id] ?? { type: "choice", choices: [] };
    $: choices = info.choices ?? [];
    $: value = $params[id] ?? 0;
    $: index = Math.min(choices.length - 1, Math.max(0, Math.round(value)));

    function onChange (e)
    {
        send("paramChange", { id, value: Number(e.target.value) });
    }
</script>

<label class="select-param">
    {#if label}
        <span class="label">{label}</span>
    {/if}
    <select {id} value={index} on:change={onChange}>
        {#each choices as choice, i}
            <option value={i}>{choice}</option>
        {/each}
    </select>
</label>

<style>
    .select-param {
        display: flex;
        flex-direction: column;
        gap: 2px;
        min-width: 0;
    }

    .label {
        font-size: 9px;
        color: #8b93a3;
        text-transform: uppercase;
        letter-spacing: 0.4px;
    }

    select {
        background: #23262e;
        color: #d6dae2;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        font-size: 11px;
        padding: 3px 4px;
        min-width: 0;
        width: 100%;
    }

    select:focus {
        outline: 1px solid #e8a33d;
    }
</style>