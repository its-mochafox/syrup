import { defineConfig } from "vite";
import { svelte } from "@sveltejs/vite-plugin-svelte";

// The built assets are embedded into the plugin binary and served through the
// JUCE WebBrowserComponent resource provider, which maps URLs like
// /index.html and /assets/... onto the embedded byte arrays. The default
// absolute base therefore works for both the embedded and the dev-server
// (SYRUP_UI_DEV_URL) cases.
export default defineConfig({
    plugins: [svelte()],
    build: {
        target: "es2020",
        outDir: "dist",
        emptyOutDir: true,
    },
    server: {
        port: 5173,
        strictPort: true,
    },
});