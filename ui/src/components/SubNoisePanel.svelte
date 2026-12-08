<script>
    import Knob from "./Knob.svelte";
    import ToggleParam from "./ToggleParam.svelte";
</script>

<section class="panel">
    <header class="panel-header">
        <h2>Sub / Noise</h2>
    </header>

    <div class="row">
        <ToggleParam id="sub.enabled" label="Sub" />
        <Knob id="sub.octave" label="Oct" size={38} />
        <Knob id="sub.level" label="Level" size={38} />
    </div>

    <div class="row">
        <ToggleParam id="noise.enabled" label="Noise" />
        <Knob id="noise.level" label="Level" size={38} />
        <Knob id="noise.color" label="Colour" size={38} />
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