// Display-value <-> normalised-value conversion and value formatting.
//
// The plugin speaks display values over the bridge (Hz, seconds, choice
// indices, booleans); the conversions below mirror the C++ side, including
// the exponential (log) skew used for cutoffs, envelope times and LFO rates.

const clamp01 = (v) => Math.min(1, Math.max(0, v));

const DEFAULT_INFO = { type: "float", min: 0, max: 1 };

export function normalizedFromDisplay (value, info)
{
    info = info ?? DEFAULT_INFO;

    if (info.type === "choice")
    {
        const n = info.choices?.length ?? 1;
        return n > 1 ? clamp01(value / (n - 1)) : 0;
    }

    if (info.type === "bool")
        return value ? 1 : 0;

    const { min, max } = info;
    if (info.log && min > 0)
        return clamp01(Math.log(value / min) / Math.log(max / min));

    return max > min ? clamp01((value - min) / (max - min)) : 0;
}

export function displayFromNormalized (norm, info)
{
    info = info ?? DEFAULT_INFO;
    const n = clamp01(norm);

    if (info.type === "choice")
        return Math.round(n * ((info.choices?.length ?? 2) - 1));

    if (info.type === "bool")
        return n >= 0.5;

    const { min, max } = info;
    if (info.log && min > 0)
        return min * Math.pow(max / min, n);

    return min + (max - min) * n;
}

function formatTime (v)
{
    if (v < 1)
        return `${Math.round(v * 1000)} ms`;
    return `${v.toFixed(2)} s`;
}

function formatHz (v)
{
    if (v >= 1000)
        return `${(v / 1000).toFixed(2)} kHz`;
    return `${v.toFixed(1)} Hz`;
}

export function formatValue (value, info, id)
{
    info = info ?? DEFAULT_INFO;

    if (typeof value === "boolean")
        return value ? "on" : "off";

    if (info.type === "choice")
        return info.choices?.[value] ?? String(value);

    if (id.includes("cutoff"))
        return formatHz(value);

    if (id.startsWith("env") && (id.endsWith(".attack") || id.endsWith(".decay") || id.endsWith(".release")))
        return formatTime(value);

    if (id.startsWith("lfo") && id.endsWith(".rate"))
        return formatHz(value);

    if (id === "voice.glide.time")
        return formatTime(value);

    if (id.endsWith(".coarse") || id.endsWith(".fine") || id === "tune")
        return `${value > 0 ? "+" : ""}${Math.round(value)}`;

    if (id === "sub.octave")
        return `${value > 0 ? "+" : ""}${value.toFixed(2)} oct`;

    if (id.endsWith(".unison.count") || id === "voice.poly")
        return String(Math.round(value));

    return `${Math.round(value * 100)}%`;
}