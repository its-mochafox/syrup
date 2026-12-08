<script>
    import { params } from "../lib/stores.js";
    import Knob from "./Knob.svelte";

    export let env; // 1..4

    $: p = (suffix) => `env${env}.${suffix}`;
    $: attack = $params[p("attack")] ?? 0.01;
    $: decay = $params[p("decay")] ?? 0.2;
    $: sustain = $params[p("sustain")] ?? 0.7;
    $: release = $params[p("release")] ?? 0.3;

    let canvas;

    function draw ()
    {
        const ctx = canvas?.getContext("2d");
        if (! ctx)
            return;

        const w = canvas.width;
        const h = canvas.height;

        ctx.fillStyle = "#14161b";
        ctx.fillRect(0, 0, w, h);

        // Time axis: show 2 seconds, log-compressed so short and long times
        // are both visible.
        const total = 2.0;
        const xOf = (t) => Math.min(w, (Math.log(1 + t * 50) / Math.log(1 + total * 50)) * w);
        const yOf = (v) => h - 4 - v * (h - 8);

        // Attack -> decay -> sustain plateau -> release.
        const aEnd = xOf(attack);
        const dEnd = aEnd + xOf(decay) * 0.4;
        const sEnd = w * 0.62;
        const rEnd = w;

        ctx.strokeStyle = "#5a8dee";
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.moveTo(0, yOf(0));
        ctx.lineTo(aEnd, yOf(1));
        ctx.lineTo(dEnd, yOf(sustain));
        ctx.lineTo(sEnd, yOf(sustain));
        ctx.lineTo(rEnd, yOf(0));
        ctx.stroke();

        ctx.fillStyle = "#4a5060";
        ctx.font = "9px sans-serif";
        ctx.fillText(`ENV ${env}`, 6, 12);
    }

    // Redraw on any envelope parameter change.
    $: if (canvas)
        draw();
</script>

<section class="panel">
    <canvas bind:this={canvas} width="150" height="56" class="env-display"></canvas>
    <div class="knob-row">
        <Knob id={p("attack")} label="A" size={34} />
        <Knob id={p("decay")} label="D" size={34} />
        <Knob id={p("sustain")} label="S" size={34} />
        <Knob id={p("release")} label="R" size={34} />
    </div>
</section>

<style>
    .panel {
        display: flex;
        flex-direction: column;
        gap: 4px;
        align-items: center;
    }

    .env-display {
        width: 150px;
        height: 56px;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        background: #14161b;
    }

    .knob-row {
        display: flex;
        gap: 4px;
    }
</style>