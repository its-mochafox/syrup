#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <vector>

/** Manages factory presets (embedded) and user presets (JSON files on disk).

    Preset JSON format:
    {
      "name": "Init",
      "parameters": { "<parameterId>": <display value>, ... }
    }

    Values are stored as display values (Hz, seconds, choice indices, 0/1 for
    bools) and converted to normalised values through the APVTS ranges on load.
*/
class PresetManager
{
public:
    struct PresetInfo
    {
        juce::String name;
        bool isFactory = false;
        juce::File file; // empty for factory presets
    };

    PresetManager();

    std::vector<PresetInfo> getAllPresets() const;

    /** Returns the preset JSON for the given preset (empty string if missing). */
    juce::String getPresetJson (const PresetInfo& info) const;

    /** Applies a preset JSON's parameters to the APVTS. Returns false on parse errors. */
    static bool applyPresetJson (const juce::String& json, juce::AudioProcessorValueTreeState& apvts);

    bool saveUserPreset (const juce::String& name, const juce::String& json) const;
    bool deleteUserPreset (const juce::String& name) const;

    static juce::String sanitisePresetName (const juce::String& name);
    static juce::File getUserPresetDirectory();

private:
    std::vector<PresetInfo> factoryPresets_;
};