<script>
    import { presetList, currentPreset } from "../lib/stores.js";
    import { send } from "../lib/bridge.js";
    import Knob from "./Knob.svelte";
    import PromptModal from "./PromptModal.svelte";

    let selectedPreset = "";
    let saveModal = false;
    let deleteModal = false;

    // Follow the host's current-preset updates unless the user is picking.
    $: if ($currentPreset && selectedPreset !== $currentPreset)
        selectedPreset = $currentPreset;

    function onLoad (e)
    {
        selectedPreset = e.target.value;
        send("loadPreset", { name: selectedPreset });
    }

    function onSaveSubmit (e)
    {
        saveModal = false;
        if (e.detail.value)
            send("savePreset", { name: e.detail.value });
    }

    function onDeleteSubmit ()
    {
        deleteModal = false;
        if (selectedPreset)
            send("deletePreset", { name: selectedPreset });
    }

    $: isSelectedFactory = $presetList.find((p) => p.name === selectedPreset)?.isFactory ?? false;
</script>

<div class="preset-bar">
    <div class="preset-controls">
        <select value={selectedPreset} on:change={onLoad} title="Load preset">
            <option value="" disabled>— preset —</option>
            {#each $presetList as preset (preset.name)}
                <option value={preset.name}>{preset.name}{preset.isFactory ? "" : " *"}</option>
            {/each}
        </select>
        <button on:click={() => (saveModal = true)} title="Save as a new user preset">Save</button>
        <button on:click={() => (deleteModal = true)} disabled={isSelectedFactory || !selectedPreset} title="Delete user preset">
            Del
        </button>
    </div>

    <div class="master">
        <Knob id="tune" label="Tune" size={40} />
    </div>

    <div class="macros">
        {#each [1, 2, 3, 4] as m}
            <Knob id={`macro${m}`} label={`Macro ${m}`} size={40} />
        {/each}
    </div>
</div>

{#if saveModal}
    <PromptModal
        title="Save preset as"
        initialValue={selectedPreset}
        on:submit={onSaveSubmit}
        on:cancel={() => (saveModal = false)}
    />
{/if}

{#if deleteModal}
    <PromptModal
        title="Delete preset"
        confirmMode={true}
        on:submit={onDeleteSubmit}
        on:cancel={() => (deleteModal = false)}
    >
        Delete "{selectedPreset}"? This cannot be undone.
    </PromptModal>
{/if}

<style>
    .preset-bar {
        display: flex;
        align-items: center;
        gap: 16px;
        padding: 8px 12px;
        background: #1c1f26;
        border-bottom: 1px solid #2a2e38;
    }

    .preset-controls {
        display: flex;
        gap: 6px;
        align-items: center;
        flex: 1;
        min-width: 0;
    }

    .preset-controls select {
        background: #23262e;
        color: #d6dae2;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        font-size: 12px;
        padding: 5px 6px;
        max-width: 260px;
    }

    .preset-controls button {
        background: #23262e;
        color: #d6dae2;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        font-size: 11px;
        padding: 5px 10px;
        cursor: pointer;
    }

    .preset-controls button:hover:not(:disabled) {
        border-color: #e8a33d;
        color: #e8a33d;
    }

    .preset-controls button:disabled {
        opacity: 0.4;
        cursor: default;
    }

    .macros {
        display: flex;
        gap: 10px;
    }
</style>