#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PresetManager.h"
#include "VoiceManager.h"

#include <vector>

class SyrupProcessor : public juce::AudioProcessor
{
public:
    SyrupProcessor();
    ~SyrupProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Syrup"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const noexcept { return apvts; }
    PresetManager& getPresetManager() noexcept { return presetManager_; }
    const std::vector<syrup::Wavetable>& getFactoryTables() const noexcept { return factoryTables_; }

    /** Serialises the current parameter state as preset JSON (display values). */
    juce::String getCurrentPresetJson();

    // Preset operations used by the editor / UI.
    void loadPresetByName (const juce::String& name);
    juce::String getPresetListJson() const;
    bool saveCurrentPresetAs (const juce::String& name);
    void deletePresetByName (const juce::String& name);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void collectVoiceSettings (syrup::VoiceSettings& out) const;
    void handleMidi (juce::MidiBuffer& midi);

    float getFloatParam (const juce::String& id) const;
    int getIntParam (const juce::String& id) const;
    bool getBoolParam (const juce::String& id) const;
    int getChoiceParam (const juce::String& id) const;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presetManager_;
    std::vector<syrup::Wavetable> factoryTables_;
    syrup::VoiceManager voiceManager_;

    juce::String currentPresetName_ { "Init" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SyrupProcessor)
};