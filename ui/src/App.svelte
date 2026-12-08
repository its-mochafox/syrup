<script>
    import { onMount } from "svelte";
    import { paramInfo, params, presetList, tableData } from "./lib/stores.js";
    import { send, onHostEvent, hasBridge } from "./lib/bridge.js";

    import PresetBar from "./components/PresetBar.svelte";
    import OscillatorPanel from "./components/OscillatorPanel.svelte";
    import SubNoisePanel from "./components/SubNoisePanel.svelte";
    import FilterPanel from "./components/FilterPanel.svelte";
    import EnvelopePanel from "./components/EnvelopePanel.svelte";
    import LfoPanel from "./components/LfoPanel.svelte";
    import ModMatrix from "./components/ModMatrix.svelte";
    import VoicesPanel from "./components/VoicesPanel.svelte";

    // Fallback parameter metadata for running the UI in a plain browser
    // (vite dev) without the plugin host.
    const fallbackInfo = {
        tune: { type: "float", min: -100, max: 100 },
        "oscA.table": { type: "choice", choices: ["Off", "Sine", "Shape Morph", "PWM Sweep", "Saw Stack", "Formant", "Analog", "Vowel", "Phase"] },
        "oscA.position": { type: "float", min: 0, max: 1 },
        "oscA.coarse": { type: "int", min: -48, max: 48 },
        "oscA.fine": { type: "int", min: -50, max: 50 },
        "oscA.level": { type: "float", min: 0, max: 1 },
        "oscA.unison.count": { type: "int", min: 1, max: 16 },
        "oscA.unison.detune": { type: "float", min: 0, max: 50 },
        "oscA.unison.spread": { type: "float", min: 0, max: 1 },
        "oscA.unison.blend": { type: "float", min: 0, max: 1 },
        "oscA.unison.randomPhase": { type: "bool" },
        "filter.enabled": { type: "bool" },
        "filter.type": { type: "choice", choices: ["LP", "HP", "BP", "Notch"] },
        "filter.cutoff": { type: "float", min: 20, max: 20000, log: true },
        "filter.res": { type: "float", min: 0, max: 1 },
        "filter.drive": { type: "float", min: 0, max: 1 },
        "filter.ladder": { type: "bool" },
    };

    onMount(() => {
        const offs = [
            onHostEvent("paramInfo", (list) => {
                const info = {};
                for (const entry of list ?? [])
                    info[entry.id] = entry;
                paramInfo.set(info);
            }),
            onHostEvent("state", (state) => {
                params.set(state?.parameters ?? {});
            }),
            onHostEvent("presetList", (list) => presetList.set(list ?? [])),
            onHostEvent("tableData", (data) =>
                tableData.update((t) => ({ ...t, [data.osc]: data.frames }))
            ),
        ];

        if (! hasBridge)
            paramInfo.set(fallbackInfo);

        // Ask the host for everything once the UI is up.
        send("ready");

        return () => offs.forEach((off) => off());
    });
</script>

<div class="app">
    <PresetBar />

    <div class="columns">
        <div class="column left">
            <OscillatorPanel osc="A" />
            <SubNoisePanel />
        </div>

        <div class="column middle">
            <FilterPanel />

            <div class="env-row">
                {#each [1, 2, 3, 4] as env}
                    <EnvelopePanel {env} />
                {/each}
            </div>

            <div class="lfo-row">
                {#each [1, 2, 3, 4] as lfo}
                    <LfoPanel {lfo} />
                {/each}
            </div>

            <ModMatrix />
        </div>

        <div class="column right">
            <OscillatorPanel osc="B" />
            <VoicesPanel />
        </div>
    </div>
</div>

<style>
    .app {
        width: 1000px;
        height: 620px;
        display: flex;
        flex-direction: column;
        background: #181a20;
        color: #d6dae2;
        font-family: "Inter", "Helvetica Neue", Arial, sans-serif;
        overflow: hidden;
    }

    .columns {
        flex: 1;
        display: flex;
        gap: 12px;
        padding: 12px;
        min-height: 0;
    }

    .column {
        display: flex;
        flex-direction: column;
        gap: 12px;
        min-height: 0;
    }

    .column.left,
    .column.right {
        width: 250px;
        flex-shrink: 0;
    }

    .column.middle {
        flex: 1;
        min-width: 0;
        overflow-y: auto;
    }

    .env-row,
    .lfo-row {
        display: flex;
        gap: 8px;
        flex-wrap: wrap;
    }
</style>