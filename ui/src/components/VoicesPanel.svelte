<script>
    import Knob from "./Knob.svelte";
    import SelectParam from "./SelectParam.svelte";
    import ToggleParam from "./ToggleParam.svelte";
</script>

<section class="panel">
    <header class="panel-header">
        <h2>Voices</h2>
    </header>

    <div class="row">
        <SelectParam id="voice.mode" label="Mode" />
        <Knob id="voice.poly" label="Poly" size={38} />
    </div>

    <div class="row">
        <ToggleParam id="voice.glide.enabled" label="Glide" />
        <Knob id="voice.glide.time" label="Time" size={38} />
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

    .row {
        display: flex;
        gap: 10px;
        align-items: flex-end;
    }
</style>