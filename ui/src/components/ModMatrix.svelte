<script>
    import { paramInfo } from "../lib/stores.js";
    import Knob from "./Knob.svelte";
    import SelectParam from "./SelectParam.svelte";

    const NUM_SLOTS = 16;

    $: slots = Array.from({ length: NUM_SLOTS }, (_, i) => ({
        source: `mod${i}.source`,
        dest: `mod${i}.dest`,
        amount: `mod${i}.amount`,
        curve: `mod${i}.curve`,
    }));
</script>

<section class="panel">
    <header class="panel-header">
        <h2>Mod Matrix</h2>
    </header>

    <div class="slot-list">
        {#each slots as slot, i}
            <div class="slot">
                <span class="slot-num">{i + 1}</span>
                <SelectParam id={slot.source} label="Src" />
                <span class="arrow">→</span>
                <SelectParam id={slot.dest} label="Dest" />
                <Knob id={slot.amount} label="Amt" size={32} />
                <Knob id={slot.curve} label="Crv" size={32} />
            </div>
        {/each}
    </div>
</section>

<style>
    .panel {
        display: flex;
        flex-direction: column;
        gap: 6px;
        min-height: 0;
    }

    .panel-header h2 {
        margin: 0;
        font-size: 12px;
        font-weight: 600;
        color: #d6dae2;
        text-transform: uppercase;
        letter-spacing: 1px;
    }

    .slot-list {
        display: flex;
        flex-direction: column;
        gap: 4px;
        overflow-y: auto;
        min-height: 0;
        padding-right: 4px;
    }

    .slot {
        display: flex;
        gap: 6px;
        align-items: flex-end;
        background: #1c1f26;
        border: 1px solid #2a2e38;
        border-radius: 4px;
        padding: 4px 6px;
    }

    .slot-num {
        color: #4a5060;
        font-size: 10px;
        width: 14px;
        text-align: right;
        padding-bottom: 6px;
    }

    .arrow {
        color: #e8a33d;
        padding-bottom: 6px;
    }

    .slot :global(.select-param) {
        flex: 1;
    }
</style>