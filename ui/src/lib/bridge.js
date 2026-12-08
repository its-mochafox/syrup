// Communication with the JUCE WebBrowserComponent host.
//
//   JS  -> C++:  window.__JUCE__.backend.emitEvent("uiEvent", payload)
//                handled by SyrupEditor::handleUiEvent
//   C++ -> JS:   window.__JUCE__.backend.addEventListener(eventId, cb)
//                fed by emitEventIfBrowserIsVisible("paramInfo" | "state" |
//                "presetList" | "tableData", ...)
//
// When the UI runs outside the plugin (plain browser during development) the
// bridge is absent; send() becomes a no-op and the app falls back to defaults.

export const hasBridge = typeof window !== "undefined" && !!window.__JUCE__?.backend;

export function send (action, extra = {})
{
    if (! hasBridge)
        return;

    window.__JUCE__.backend.emitEvent("uiEvent", { action, ...extra });
}

export function onHostEvent (name, callback)
{
    if (! hasBridge)
        return () => {};

    const registration = window.__JUCE__.backend.addEventListener(name, callback);
    return () => window.__JUCE__.backend.removeEventListener(registration);
}