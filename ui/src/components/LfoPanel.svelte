<script>
    import { params, paramInfo } from "../lib/stores.js";
    import Knob from "./Knob.svelte";
    import SelectParam from "./SelectParam.svelte";

    export let lfo; // 1..4

    $: p = (suffix) => `lfo${lfo}.${suffix}`;
    $: shape = $params[p("shape")] ?? 0;
    $: shapeInfo = $paramInfo[p("shape")] ?? { choices: [] };

    let canvas;

    // Static preview of the selected LFO shape.
    function draw ()
    {
        const ctx = canvas?.getContext("2d");
        if (! ctx)
            return;

        const w = canvas.width;
        const h = canvas.height;

        ctx.fillStyle = "#14161b";
        ctx.fillRect(0, 0, w, h);

        ctx.strokeStyle = "#5a8dee";
        ctx.lineWidth = 1.5;
        ctx.beginPath();

        const shapes = shapeInfo.choices ?? [];
        const name = shapes[shape] ?? "Sine";
        const mid = h / 2;
        const amp = h * 0.38;

        for (let x = 0; x <= w; ++x)
        {
            const t = (x / w) * 2; // two cycles
            let y;

            switch (name)
            {
                case "Tri":
                    y = mid + amp * (1 - 4 * Math.abs((((t + 0.25) % 1) + 1) % 1 - 0.5));
                    break;
                case "Saw":
                    y = mid + amp * (1 - 2 * (((t % 1) + 1) % 1));
                    break;
                case "Square":
                    y = mid + amp * ((((t % 1) + 1) % 1) < 0.5 ? 1 : -1);
                    break;
                case "S&H":
                {
                    const step = Math.floor(t * 8);
                    const r = Math.sin(step * 12.9898) * 43758.5453;
                    y = mid + amp * (2 * (r - Math.floor(r)) - 1);
                    break;
                }
                case "Smooth":
                    y = mid + amp * Math.sin(2 * Math.PI * t) * 0.8;
                    break;
                default: // Sine
                    y = mid + amp * Math.sin(2 * Math.PI * t);
            }

            if (x === 0)
                ctx.moveTo(x, y);
            else
                ctx.lineTo(x, y);
        }

        ctx.stroke();

        ctx.fillStyle = "#4a5060";
        ctx.font = "9px sans-serif";
        ctx.fillText(`LFO ${lfo}`, 6, 12);
    }

    $: if (canvas)
        draw();
</script>

<section class="panel">
    <canvas bind:this={canvas} width="96" height="44" class="lfo-display"></canvas>
    <div class="controls">
        <Knob id={p("rate")} label="Rate" size={30} />
        <SelectParam id={p("shape")} label="Shape" />
    </div>
</section>

<style>
    .panel {
        display: flex;
        flex-direction: column;
        gap: 4px;
        align-items: center;
    }

    .lfo-display {
        width: 96px;
        height: 44px;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        background: #14161b;
    }

    .controls {
        display: flex;
        gap: 4px;
        align-items: flex-end;
        width: 96px;
    }

    .controls :global(.select-param) {
        flex: 1;
        min-width: 0;
    }
</style>