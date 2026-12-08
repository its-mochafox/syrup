<script>
    import Knob from "./Knob.svelte";
    import SelectParam from "./SelectParam.svelte";
    import ToggleParam from "./ToggleParam.svelte";
    import TableDisplay from "./TableDisplay.svelte";

    export let osc; // "A" or "B"

    $: p = (suffix) => `osc${osc}.${suffix}`;
</script>

<section class="panel">
    <header class="panel-header">
        <h2>Osc {osc}</h2>
    </header>

    <div class="table-row">
        <SelectParam id={p("table")} label="Table" />
    </div>

    <TableDisplay {osc} />

    <div class="knob-row">
        <Knob id={p("position")} label="WT Pos" />
        <Knob id={p("coarse")} label="Coarse" size={38} />
        <Knob id={p("fine")} label="Fine" size={38} />
        <Knob id={p("level")} label="Level" />
    </div>

    <div class="unison">
        <div class="unison-title">Unison</div>
        <div class="knob-row">
            <Knob id={p("unison.count")} label="Voices" size={38} />
            <Knob id={p("unison.detune")} label="Detune" size={38} />
            <Knob id={p("unison.spread")} label="Spread" size={38} />
            <Knob id={p("unison.blend")} label="Blend" size={38} />
            <ToggleParam id={p("unison.randomPhase")} label="Rand" />
        </div>
    </div>
</section>

<style>
    .panel {
        display: flex;
        flex-direction: column;
        gap: 8px;
    }

    .panel-header h2 {
        margin: 0;
        font-size: 12px;
        font-weight: 600;
        color: #d6dae2;
        text-transform: uppercase;
        letter-spacing: 1px;
    }

    .table-row {
        display: flex;
        gap: 8px;
        align-items: flex-end;
    }

    .knob-row {
        display: flex;
        gap: 8px;
        flex-wrap: wrap;
        align-items: flex-start;
    }

    .unison {
        border-top: 1px solid #2a2e38;
        padding-top: 6px;
    }

    .unison-title {
        font-size: 9px;
        color: #8b93a3;
        text-transform: uppercase;
        letter-spacing: 0.6px;
        margin-bottom: 4px;
    }
</style>