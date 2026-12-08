<script>
    import { params, paramInfo } from "../lib/stores.js";
    import { send } from "../lib/bridge.js";

    export let id;
    export let label = null;

    $: info = $paramInfo[id] ?? { type: "bool" };
    $: value = $params[id] ?? false;

    function onClick ()
    {
        send("paramChange", { id, value: !value });
    }
</script>

<button class="toggle" class:on={value} on:click={onClick} title={info.name ?? id}>
    <span class="dot"></span>
    <span class="label">{label ?? info.name ?? id}</span>
</button>

<style>
    .toggle {
        display: flex;
        align-items: center;
        gap: 6px;
        background: #23262e;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        color: #8b93a3;
        cursor: pointer;
        font-size: 10px;
        padding: 4px 8px;
        text-transform: uppercase;
        letter-spacing: 0.4px;
    }

    .toggle .dot {
        width: 8px;
        height: 8px;
        border-radius: 50%;
        background: #3a3f4c;
    }

    .toggle.on {
        color: #e8a33d;
        border-color: #e8a33d66;
    }

    .toggle.on .dot {
        background: #e8a33d;
        box-shadow: 0 0 6px #e8a33d88;
    }
</style>