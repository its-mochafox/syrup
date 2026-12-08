<script>
    import Knob from "./Knob.svelte";
    import SelectParam from "./SelectParam.svelte";
    import ToggleParam from "./ToggleParam.svelte";
</script>

<section class="panel">
    <header class="panel-header">
        <h2>Filter</h2>
        <ToggleParam id="filter.enabled" label="On" />
    </header>

    <div class="row">
        <SelectParam id="filter.type" label="Type" />
        <ToggleParam id="filter.ladder" label="Ladder" />
    </div>

    <div class="knob-row">
        <Knob id="filter.cutoff" label="Cutoff" />
        <Knob id="filter.res" label="Res" />
        <Knob id="filter.drive" label="Drive" />
    </div>
</section>

<style>
    .panel {
        display: flex;
        flex-direction: column;
        gap: 8px;
    }

    .panel-header {
        display: flex;
        justify-content: space-between;
        align-items: center;
    }

    .panel-header h2 {
        margin: 0;
        font-size: 12px;
        font-weight: 600;
        color: #d6dae2;
        text-transform: uppercase;
        letter-spacing: 1px;
    }

    .row {
        display: flex;
        gap: 8px;
        align-items: flex-end;
    }

    .knob-row {
        display: flex;
        gap: 10px;
        flex-wrap: wrap;
    }
</style>