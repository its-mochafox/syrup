import { writable } from "svelte/store";

// Parameter metadata pushed by the host: id -> { name, type, min?, max?,
// choices?, log? }.
export const paramInfo = writable({});

// Current display values: id -> number | boolean.
export const params = writable({});

// Factory + user presets: [{ name, isFactory }].
export const presetList = writable([]);

// Name of the currently loaded preset.
export const currentPreset = writable("");

// Wavetable frames for the osc display: { A: number[][] | null, B: ... }.
export const tableData = writable({ A: null, B: null });