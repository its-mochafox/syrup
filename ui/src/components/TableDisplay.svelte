<script>
    import { onMount } from "svelte";
    import { params, tableData } from "../lib/stores.js";
    import { send } from "../lib/bridge.js";

    export let osc; // "A" or "B"

    let canvas;

    $: tableId = `osc${osc}.table`;
    $: tableChoice = $params[tableId] ?? 0;
    $: position = $params[`osc${osc}.position`] ?? 0.5;
    $: frames = $tableData[osc];

    // Ask the host for frame data on mount and whenever the selected table
    // changes (the host answers with a tableData event).
    $: if (typeof window !== "undefined")
        send("requestTable", { osc, tableChoice });

    function draw ()
    {
        const ctx = canvas?.getContext("2d");
        if (! ctx)
            return;

        const w = canvas.width;
        const h = canvas.height;

        ctx.fillStyle = "#14161b";
        ctx.fillRect(0, 0, w, h);

        if (! frames || frames.length === 0)
        {
            ctx.fillStyle = "#4a5060";
            ctx.font = "11px sans-serif";
            ctx.fillText("off", 8, h / 2 + 4);
            return;
        }

        const rowH = h / frames.length;

        ctx.strokeStyle = "#5a8dee";
        ctx.lineWidth = 1;

        frames.forEach((frame, f) => {
            const yMid = (f + 0.5) * rowH;
            const amp = Math.min(rowH * 0.45, 12);

            ctx.beginPath();
            frame.forEach((s, i) => {
                const x = (i / (frame.length - 1)) * w;
                const y = yMid - s * amp;
                if (i === 0)
                    ctx.moveTo(x, y);
                else
                    ctx.lineTo(x, y);
            });
            ctx.stroke();
        });

        // Position marker.
        const x = position * w;
        ctx.strokeStyle = "#e8a33d";
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.moveTo(x, 0);
        ctx.lineTo(x, h);
        ctx.stroke();
    }

    onMount(() => requestAnimationFrame(draw));

    // Redraw whenever the frames, the position or the canvas change.
    $: if (canvas)
        draw();
</script>

<canvas bind:this={canvas} width="480" height="120" class="table-display"></canvas>

<style>
    .table-display {
        width: 100%;
        height: 72px;
        border: 1px solid #3a3f4c;
        border-radius: 4px;
        background: #14161b;
        display: block;
    }
</style>