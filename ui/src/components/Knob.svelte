<script>
    import { params, paramInfo } from "../lib/stores.js";
    import { send } from "../lib/bridge.js";
    import { normalizedFromDisplay, displayFromNormalized, formatValue } from "../lib/format.js";

    export let id;
    export let label = null;
    export let size = 44;

    $: info = $paramInfo[id] ?? { type: "float", min: 0, max: 1 };
    $: storeValue = $params[id];
    $: displayValue = storeValue ?? defaultValue(info);

    // While dragging we track the value locally so the knob never fights the
    // (slightly delayed) state push from the plugin.
    let localValue = null;
    let dragging = false;
    let startY = 0;
    let startNorm = 0;

    function defaultValue (info)
    {
        if (! info)
            return 0;
        if (info.type === "choice") return 0;
        if (info.type === "bool") return false;
        return info.min ?? 0;
    }

    function currentNorm ()
    {
        const v = localValue ?? displayValue;
        return normalizedFromDisplay(v, info ?? {});
    }

    function setFromNorm (norm)
    {
        const v = displayFromNormalized(norm, info);
        localValue = v;
        send("paramChange", { id, value: v });
    }

    function onPointerDown (e)
    {
        dragging = true;
        startY = e.clientY;
        startNorm = currentNorm();
        e.target.setPointerCapture(e.pointerId);
        e.preventDefault();
    }

    function onPointerMove (e)
    {
        if (! dragging)
            return;

        const fine = e.shiftKey ? 0.25 : 1;
        const dy = (startY - e.clientY) / 150;
        setFromNorm(Math.min(1, Math.max(0, startNorm + dy * fine)));
    }

    function onPointerUp (e)
    {
        dragging = false;
        localValue = null;
        e.target.releasePointerCapture(e.pointerId);
    }

    function onWheel (e)
    {
        e.preventDefault();
        const step = e.shiftKey ? 0.002 : 0.02;
        setFromNorm(Math.min(1, Math.max(0, currentNorm() + (e.deltaY < 0 ? step : -step))));
    }

    function onDblClick ()
    {
        // Reset to the parameter default when the host reports one; otherwise
        // to the middle of the range.
        setFromNorm(info.defaultNormalized ?? 0.5);
    }

    // Computed inline (not via currentNorm()) so Svelte tracks the reactive
    // dependencies and evaluates this after `info`/`displayValue` are set.
    $: norm = normalizedFromDisplay(localValue ?? displayValue, info ?? {});
    $: angle = -135 + norm * 270;
    $: shown = localValue ?? displayValue;
</script>

<div class="knob" class:dragging title="{info.name ?? id}">
    <div
        class="dial"
        style="width:{size}px;height:{size}px"
        role="slider"
        aria-label={info.name ?? id}
        aria-valuenow={shown}
        tabindex="0"
        on:pointerdown={onPointerDown}
        on:pointermove={onPointerMove}
        on:pointerup={onPointerUp}
        on:pointercancel={onPointerUp}
        on:wheel|passive={onWheel}
        on:dblclick={onDblClick}
    >
        <svg viewBox="0 0 40 40">
            <circle class="track" cx="20" cy="20" r="17" />
            <circle
                class="fill"
                cx="20"
                cy="20"
                r="17"
                stroke-dasharray="{(norm * 267).toFixed(1)} 267"
                transform="rotate(135 20 20)"
            />
            <line class="pointer" x1="20" y1="20" x2="20" y2="7" transform="rotate({angle} 20 20)" />
        </svg>
    </div>
    <div class="value">{formatValue(shown, info, id)}</div>
    <div class="label">{label ?? info.name ?? id}</div>
</div>

<style>
    .knob {
        display: flex;
        flex-direction: column;
        align-items: center;
        gap: 2px;
        user-select: none;
    }

    .dial {
        cursor: ns-resize;
        touch-action: none;
    }

    .dial svg {
        width: 100%;
        height: 100%;
        display: block;
    }

    .track {
        fill: #23262e;
        stroke: #3a3f4c;
        stroke-width: 2;
    }

    .fill {
        fill: none;
        stroke: #e8a33d;
        stroke-width: 3;
        stroke-linecap: round;
    }

    .pointer {
        stroke: #d6dae2;
        stroke-width: 2.5;
        stroke-linecap: round;
    }

    .dragging .fill {
        stroke: #f7b955;
    }

    .value {
        font-size: 10px;
        color: #e8a33d;
        font-variant-numeric: tabular-nums;
        white-space: nowrap;
    }

    .label {
        font-size: 9px;
        color: #8b93a3;
        text-transform: uppercase;
        letter-spacing: 0.4px;
        white-space: nowrap;
        overflow: hidden;
        text-overflow: ellipsis;
        max-width: 72px;
        text-align: center;
    }
</style>