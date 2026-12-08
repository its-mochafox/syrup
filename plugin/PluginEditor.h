#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "PluginProcessor.h"

#include <atomic>
#include <memory>
#include <utility>
#include <vector>

/** Marks the editor state dirty when a parameter value changes. */
class ChangeFlagListener : public juce::AudioProcessorParameter::Listener
{
public:
    explicit ChangeFlagListener (std::atomic<bool>& flag) noexcept : flag (flag) {}

    void parameterValueChanged (int, float) override { flag.store (true); }
    void parameterGestureChanged (int, bool) override {}

private:
    std::atomic<bool>& flag;
};

/** WebView-based editor. The TypeScript/Vite frontend is embedded as binary
    assets and served through a WebBrowserComponent resource provider. Set the
    SYRUP_UI_DEV_URL environment variable to load the UI from a dev server
    (e.g. http://localhost:5173) instead.
*/
class SyrupEditor : public juce::AudioProcessorEditor,
                    private juce::Timer
{
public:
    explicit SyrupEditor (SyrupProcessor& processor);
    ~SyrupEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    static std::optional<juce::WebBrowserComponent::Resource> serveAsset (const juce::String& path);
    static juce::String mimeTypeFor (const juce::String& path);

    void handleUiEvent (juce::var payload);
    void handleParamChange (juce::var payload);
    void pushStateToUi();
    void pushParamInfo();
    void pushPresetList();
    void pushTableData (const juce::String& osc);
    void timerCallback() override;

    SyrupProcessor& processor_;
    std::unique_ptr<juce::WebBrowserComponent> browser_;

    std::atomic<bool> stateDirty_ { false };

    // Listeners that mark the state dirty when any parameter changes
    // (host automation, preset loads, ...). Paired with their parameter so
    // they can be removed again in the destructor.
    std::vector<std::pair<juce::AudioProcessorParameter*, std::unique_ptr<ChangeFlagListener>>> changeListeners_;
};