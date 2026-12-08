#include "PluginProcessor.h"
#include "ParameterIDs.h"

#include "PluginEditor.h"
#include "WavetableFactory.h"

#include <algorithm>
#include <cmath>

namespace params = syrup::params;

namespace
{
juce::NormalisableRange<float> logRange (float start, float end)
{
    return { start,
             end,
             [] (float s, float e, float p) { return s * std::pow (e / s, p); },
             [] (float s, float e, float v) { return std::log (v / s) / std::log (e / s); } };
}

juce::NormalisableRange<float> linearRange (float start, float end)
{
    return juce::NormalisableRange<float> (start, end);
}
} // namespace

SyrupProcessor::SyrupProcessor()
    : apvts (*this, nullptr, juce::Identifier ("PARAMS"), createParameterLayout())
{
    factoryTables_ = syrup::createAllFactoryWavetables();
}

SyrupProcessor::~SyrupProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout SyrupProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> layout;

    const auto add = [&layout] (auto* parameter)
    {
        layout.push_back (std::unique_ptr<juce::RangedAudioParameter> (parameter));
    };

    // Master
    add (new juce::AudioParameterFloat (juce::ParameterID { params::tune, 1 }, "Tune",
                                        linearRange (-100.0f, 100.0f), 0.0f));

    // Oscillators
    const auto addOscillator = [&] (const juce::String& prefix, int tableDefault)
    {
        add (new juce::AudioParameterChoice (juce::ParameterID { prefix + ".table", 1 }, prefix + " Table",
                                             params::tableChoices(), tableDefault));
        add (new juce::AudioParameterFloat (juce::ParameterID { prefix + ".position", 1 }, prefix + " WT Position",
                                            linearRange (0.0f, 1.0f), 0.5f));
        add (new juce::AudioParameterInt (juce::ParameterID { prefix + ".coarse", 1 }, prefix + " Coarse",
                                          -48, 48, 0));
        add (new juce::AudioParameterInt (juce::ParameterID { prefix + ".fine", 1 }, prefix + " Fine",
                                          -50, 50, 0));
        add (new juce::AudioParameterFloat (juce::ParameterID { prefix + ".level", 1 }, prefix + " Level",
                                            linearRange (0.0f, 1.0f), 1.0f));
        add (new juce::AudioParameterInt (juce::ParameterID { prefix + ".unison.count", 1 }, prefix + " Unison Voices",
                                          1, 16, 1));
        add (new juce::AudioParameterFloat (juce::ParameterID { prefix + ".unison.detune", 1 }, prefix + " Unison Detune",
                                            linearRange (0.0f, 50.0f), 0.0f));
        add (new juce::AudioParameterFloat (juce::ParameterID { prefix + ".unison.spread", 1 }, prefix + " Unison Spread",
                                            linearRange (0.0f, 1.0f), 0.0f));
        add (new juce::AudioParameterFloat (juce::ParameterID { prefix + ".unison.blend", 1 }, prefix + " Unison Blend",
                                            linearRange (0.0f, 1.0f), 0.5f));
        add (new juce::AudioParameterBool (juce::ParameterID { prefix + ".unison.randomPhase", 1 },
                                           prefix + " Random Phase", false));
    };

    addOscillator ("oscA", 4); // Saw Stack
    addOscillator ("oscB", 0); // Off

    // Sub
    add (new juce::AudioParameterBool (juce::ParameterID { params::subEnabled, 1 }, "Sub Enabled", false));
    add (new juce::AudioParameterFloat (juce::ParameterID { params::subOctave, 1 }, "Sub Octave",
                                        linearRange (-2.0f, 0.0f), -1.0f));
    add (new juce::AudioParameterFloat (juce::ParameterID { params::subLevel, 1 }, "Sub Level",
                                        linearRange (0.0f, 1.0f), 0.0f));

    // Noise
    add (new juce::AudioParameterBool (juce::ParameterID { params::noiseEnabled, 1 }, "Noise Enabled", false));
    add (new juce::AudioParameterFloat (juce::ParameterID { params::noiseLevel, 1 }, "Noise Level",
                                        linearRange (0.0f, 1.0f), 0.0f));
    add (new juce::AudioParameterFloat (juce::ParameterID { params::noiseColour, 1 }, "Noise Colour",
                                        linearRange (0.0f, 1.0f), 0.0f));

    // Filter
    add (new juce::AudioParameterBool (juce::ParameterID { params::filterEnabled, 1 }, "Filter Enabled", true));
    add (new juce::AudioParameterChoice (juce::ParameterID { params::filterType, 1 }, "Filter Type",
                                         params::filterTypeChoices(), 0));
    add (new juce::AudioParameterFloat (juce::ParameterID { params::filterCutoff, 1 }, "Filter Cutoff",
                                        logRange (20.0f, 20000.0f), 6000.0f));
    add (new juce::AudioParameterFloat (juce::ParameterID { params::filterResonance, 1 }, "Filter Resonance",
                                        linearRange (0.0f, 1.0f), 0.1f));
    add (new juce::AudioParameterFloat (juce::ParameterID { params::filterDrive, 1 }, "Filter Drive",
                                        linearRange (0.0f, 1.0f), 0.0f));
    add (new juce::AudioParameterBool (juce::ParameterID { params::filterLadder, 1 }, "Filter Ladder Model", false));

    // Keyboard / voice
    add (new juce::AudioParameterChoice (juce::ParameterID { params::voiceMode, 1 }, "Keyboard Mode",
                                         params::keyboardModeChoices(), 0));
    add (new juce::AudioParameterInt (juce::ParameterID { params::voicePoly, 1 }, "Max Polyphony", 1, 16, 8));
    add (new juce::AudioParameterBool (juce::ParameterID { params::glideEnabled, 1 }, "Glide Enabled", false));
    add (new juce::AudioParameterFloat (juce::ParameterID { params::glideTime, 1 }, "Glide Time",
                                        linearRange (0.0f, 2.0f), 0.1f));

    // Envelopes
    for (int e = 0; e < params::numEnvelopes; ++e)
    {
        const juce::String p = juce::String ("env") + juce::String (e + 1);
        add (new juce::AudioParameterFloat (juce::ParameterID { params::envelopeAttackId (e), 1 }, p + " Attack",
                                            logRange (0.001f, 4.0f), 0.01f));
        add (new juce::AudioParameterFloat (juce::ParameterID { params::envelopeDecayId (e), 1 }, p + " Decay",
                                            logRange (0.001f, 4.0f), 0.2f));
        add (new juce::AudioParameterFloat (juce::ParameterID { params::envelopeSustainId (e), 1 }, p + " Sustain",
                                            linearRange (0.0f, 1.0f), 0.7f));
        add (new juce::AudioParameterFloat (juce::ParameterID { params::envelopeReleaseId (e), 1 }, p + " Release",
                                            logRange (0.001f, 4.0f), 0.3f));
    }

    // LFOs
    for (int l = 0; l < params::numLfos; ++l)
    {
        add (new juce::AudioParameterFloat (juce::ParameterID { params::lfoRateId (l), 1 },
                                            juce::String ("LFO") + juce::String (l + 1) + " Rate",
                                            logRange (0.05f, 20.0f), 1.0f));
        add (new juce::AudioParameterChoice (juce::ParameterID { params::lfoShapeId (l), 1 },
                                             juce::String ("LFO") + juce::String (l + 1) + " Shape",
                                             params::lfoShapeChoices(), 0));
    }

    // Macros
    for (int m = 0; m < params::numMacros; ++m)
        add (new juce::AudioParameterFloat (juce::ParameterID { params::macroId (m), 1 },
                                            juce::String ("Macro") + juce::String (m + 1),
                                            linearRange (0.0f, 1.0f), 0.0f));

    // Mod matrix
    for (int s = 0; s < params::numModSlots; ++s)
    {
        add (new juce::AudioParameterChoice (juce::ParameterID { params::modSlotSourceId (s), 1 },
                                             juce::String ("Mod") + juce::String (s) + " Source",
                                             params::modSourceChoices(), 0));
        add (new juce::AudioParameterChoice (juce::ParameterID { params::modSlotDestId (s), 1 },
                                             juce::String ("Mod") + juce::String (s) + " Destination",
                                             params::modDestChoices(), 0));
        add (new juce::AudioParameterFloat (juce::ParameterID { params::modSlotAmountId (s), 1 },
                                            juce::String ("Mod") + juce::String (s) + " Amount",
                                            linearRange (-1.0f, 1.0f), 0.0f));
        add (new juce::AudioParameterFloat (juce::ParameterID { params::modSlotCurveId (s), 1 },
                                            juce::String ("Mod") + juce::String (s) + " Curve",
                                            linearRange (-1.0f, 1.0f), 0.0f));
    }

    return { layout.begin(), layout.end() };
}

void SyrupProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    voiceManager_.prepare (sampleRate);
}

void SyrupProcessor::releaseResources()
{
    voiceManager_.allNotesOff();
}

bool SyrupProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Stereo output only.
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

float SyrupProcessor::getFloatParam (const juce::String& id) const
{
    if (auto* p = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (id)))
        return p->getNormalisableRange().convertFrom0to1 (p->get());

    return 0.0f;
}

int SyrupProcessor::getIntParam (const juce::String& id) const
{
    if (auto* p = dynamic_cast<juce::AudioParameterInt*> (apvts.getParameter (id)))
        return p->get();

    return 0;
}

bool SyrupProcessor::getBoolParam (const juce::String& id) const
{
    if (auto* p = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (id)))
        return p->get();

    return false;
}

int SyrupProcessor::getChoiceParam (const juce::String& id) const
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (id)))
        return p->getIndex();

    return 0;
}

void SyrupProcessor::handleMidi (juce::MidiBuffer& midi)
{
    for (const auto metadata : midi)
    {
        const juce::MidiMessage message = metadata.getMessage();

        if (message.isNoteOn())
        {
            voiceManager_.noteOn (message.getNoteNumber(), message.getVelocity());
        }
        else if (message.isNoteOff() || (message.isNoteOn() && message.getVelocity() == 0))
        {
            voiceManager_.noteOff (message.getNoteNumber());
        }
        else if (message.isPitchWheel())
        {
            voiceManager_.setPitchBend (message.getPitchWheelValue() / 16383.0f);
        }
        else if (message.isChannelPressure())
        {
            voiceManager_.setAftertouch (message.getChannelPressureValue() / 127.0f);
        }
        else if (message.isController() && message.getControllerNumber() == 1)
        {
            voiceManager_.setModWheel (message.getControllerValue() / 127.0f);
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            voiceManager_.allNotesOff();
        }
    }
}

void SyrupProcessor::collectVoiceSettings (syrup::VoiceSettings& out) const
{
    const auto tableFor = [this] (int choiceIndex) -> const syrup::Wavetable*
    {
        if (choiceIndex <= 0 || factoryTables_.empty())
            return nullptr;

        const int index = std::clamp (choiceIndex - 1, 0, static_cast<int> (factoryTables_.size()) - 1);
        return &factoryTables_[static_cast<std::size_t> (index)];
    };

    out.tableA = tableFor (getChoiceParam (params::oscATable));
    out.wtPositionA = getFloatParam (params::oscAPosition);
    out.coarseA = static_cast<float> (getIntParam (params::oscACoarse));
    out.fineA = static_cast<float> (getIntParam (params::oscAFine));
    out.levelA = getFloatParam (params::oscALevel);
    out.unisonA.voiceCount = getIntParam (params::oscAUnisonCount);
    out.unisonA.detuneCents = getFloatParam (params::oscAUnisonDetune);
    out.unisonA.spread = getFloatParam (params::oscAUnisonSpread);
    out.unisonA.blend = getFloatParam (params::oscAUnisonBlend);
    out.unisonA.randomPhase = getBoolParam (params::oscARandomPhase);

    out.tableB = tableFor (getChoiceParam (params::oscBTable));
    out.wtPositionB = getFloatParam (params::oscBPosition);
    out.coarseB = static_cast<float> (getIntParam (params::oscBCoarse));
    out.fineB = static_cast<float> (getIntParam (params::oscBFine));
    out.levelB = getFloatParam (params::oscBLevel);
    out.unisonB.voiceCount = getIntParam (params::oscBUnisonCount);
    out.unisonB.detuneCents = getFloatParam (params::oscBUnisonDetune);
    out.unisonB.spread = getFloatParam (params::oscBUnisonSpread);
    out.unisonB.blend = getFloatParam (params::oscBUnisonBlend);
    out.unisonB.randomPhase = getBoolParam (params::oscBRandomPhase);

    out.subEnabled = getBoolParam (params::subEnabled);
    out.subOctave = getFloatParam (params::subOctave);
    out.subLevel = getFloatParam (params::subLevel);

    out.noiseEnabled = getBoolParam (params::noiseEnabled);
    out.noiseLevel = getFloatParam (params::noiseLevel);
    out.noiseColour = getFloatParam (params::noiseColour);

    out.filterEnabled = getBoolParam (params::filterEnabled);
    out.filterType = static_cast<syrup::FilterType> (getChoiceParam (params::filterType));
    out.filterCutoffHz = getFloatParam (params::filterCutoff);
    out.filterResonance = getFloatParam (params::filterResonance);
    out.filterDrive = getFloatParam (params::filterDrive);
    out.filterLadder = getBoolParam (params::filterLadder);

    out.ampLevel = 1.0f;
    out.pan = 0.0f;
    out.tuneCents = getFloatParam (params::tune);

    for (int e = 0; e < params::numEnvelopes; ++e)
    {
        out.envelopeSettings[static_cast<std::size_t> (e)] = syrup::AdsrSettings {
            getFloatParam (params::envelopeAttackId (e)),
            getFloatParam (params::envelopeDecayId (e)),
            getFloatParam (params::envelopeSustainId (e)),
            getFloatParam (params::envelopeReleaseId (e)),
            false
        };
    }

    for (int l = 0; l < params::numLfos; ++l)
    {
        out.lfoSettings[static_cast<std::size_t> (l)] = syrup::LfoSettings {
            getFloatParam (params::lfoRateId (l)),
            0.0f,
            static_cast<syrup::LfoShape> (getChoiceParam (params::lfoShapeId (l)))
        };
    }
}

void SyrupProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    handleMidi (midiMessages);

    const int numSamples = buffer.getNumSamples();

    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (1);

    voiceManager_.setKeyboardMode (static_cast<syrup::KeyboardMode> (getChoiceParam (params::voiceMode)));
    voiceManager_.setMaxPolyphony (getIntParam (params::voicePoly));
    voiceManager_.setGlideEnabled (getBoolParam (params::glideEnabled));
    voiceManager_.setGlideTime (getFloatParam (params::glideTime));

    syrup::VoiceSettings settings;
    collectVoiceSettings (settings);

    std::vector<syrup::ModSlot> slots;
    slots.reserve (params::numModSlots);

    for (int s = 0; s < params::numModSlots; ++s)
    {
        syrup::ModSlot slot;
        slot.source = static_cast<syrup::ModSource> (getChoiceParam (params::modSlotSourceId (s)));
        slot.destination = static_cast<syrup::ModDestination> (getChoiceParam (params::modSlotDestId (s)));
        slot.amount = getFloatParam (params::modSlotAmountId (s));
        slot.curve = getFloatParam (params::modSlotCurveId (s));
        slot.enabled = slot.source != syrup::ModSource::Off && slot.amount != 0.0f;
        slots.push_back (slot);
    }

    const float macros[4] = { getFloatParam (params::macro1),
                              getFloatParam (params::macro2),
                              getFloatParam (params::macro3),
                              getFloatParam (params::macro4) };

    voiceManager_.render (left, right, numSamples, settings, slots, macros, params::numMacros);
}

juce::AudioProcessorEditor* SyrupProcessor::createEditor()
{
    return new SyrupEditor (*this);
}

int SyrupProcessor::getNumPrograms()
{
    return static_cast<int> (presetManager_.getAllPresets().size());
}

int SyrupProcessor::getCurrentProgram()
{
    const auto presets = presetManager_.getAllPresets();

    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        if (presets[static_cast<std::size_t> (i)].name == currentPresetName_)
            return i;

    return -1;
}

void SyrupProcessor::setCurrentProgram (int index)
{
    const auto presets = presetManager_.getAllPresets();

    if (index < 0 || index >= static_cast<int> (presets.size()))
        return;

    const auto& info = presets[static_cast<std::size_t> (index)];
    const auto json = presetManager_.getPresetJson (info);

    if (json.isEmpty())
        return;

    PresetManager::applyPresetJson (json, apvts);
    currentPresetName_ = info.name;
}

const juce::String SyrupProcessor::getProgramName (int index)
{
    const auto presets = presetManager_.getAllPresets();

    if (index < 0 || index >= static_cast<int> (presets.size()))
        return {};

    return presets[static_cast<std::size_t> (index)].name;
}

void SyrupProcessor::changeProgramName (int index, const juce::String& newName)
{
    const auto presets = presetManager_.getAllPresets();

    if (index < 0 || index >= static_cast<int> (presets.size()))
        return;

    auto& info = presets[static_cast<std::size_t> (index)];

    if (info.isFactory)
    {
        // Rename in memory only.
        if (info.name == currentPresetName_)
            currentPresetName_ = newName;
    }
    else
    {
        const auto json = presetManager_.getPresetJson (info);
        info.file.deleteFile();
        presetManager_.saveUserPreset (newName, json);
    }
}

juce::String SyrupProcessor::getCurrentPresetJson()
{
    auto state = apvts.copyState();

    juce::String result = "{\"name\":\"";
    result += currentPresetName_;
    result += "\",\"parameters\":{";
    bool first = true;

    for (int i = 0; i < state.getNumChildren(); ++i)
    {
        const auto child = state.getChild (i);
        const juce::String id = child.getType().toString();
        auto* parameter = apvts.getParameter (id);

        if (parameter == nullptr)
            continue;

        const float normalised = static_cast<float> (child.getProperty ("value"));
        juce::String valueString;

        if (auto* floatParam = dynamic_cast<juce::AudioParameterFloat*> (parameter))
        {
            const double display = floatParam->getNormalisableRange().convertFrom0to1 (normalised);
            valueString = juce::String (display, 7);
        }
        else if (auto* intParam = dynamic_cast<juce::AudioParameterInt*> (parameter))
        {
            valueString = juce::String (intParam->get());
        }
        else if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*> (parameter))
        {
            valueString = juce::String (choiceParam->getIndex());
        }
        else if (auto* boolParam = dynamic_cast<juce::AudioParameterBool*> (parameter))
        {
            valueString = boolParam->get() ? "true" : "false";
        }
        else
        {
            continue;
        }

        if (! first)
            result += ",";
        result += "\"" + id + "\":" + valueString;
        first = false;
    }

    result += "}}";
    return result;
}

void SyrupProcessor::loadPresetByName (const juce::String& name)
{
    for (const auto& info : presetManager_.getAllPresets())
    {
        if (info.name != name)
            continue;

        const auto json = presetManager_.getPresetJson (info);
        if (json.isEmpty())
            return;

        PresetManager::applyPresetJson (json, apvts);
        currentPresetName_ = name;
        return;
    }
}

juce::String SyrupProcessor::getPresetListJson() const
{
    const auto presets = presetManager_.getAllPresets();

    juce::String result = "[";
    for (std::size_t i = 0; i < presets.size(); ++i)
    {
        if (i > 0)
            result += ",";

        result += "{\"name\":\"" + presets[i].name.replace ("\"", "")
                  + "\",\"isFactory\":" + (presets[i].isFactory ? "true" : "false") + "}";
    }
    result += "]";
    return result;
}

bool SyrupProcessor::saveCurrentPresetAs (const juce::String& name)
{
    auto json = getCurrentPresetJson();

    // Swap the stored name for the new one.
    const auto parsed = juce::JSON::parse (json);
    if (auto* root = parsed.getDynamicObject())
    {
        root->setProperty ("name", name);
        json = juce::JSON::toString (parsed);
    }

    return presetManager_.saveUserPreset (name, json);
}

void SyrupProcessor::deletePresetByName (const juce::String& name)
{
    presetManager_.deleteUserPreset (name);
}

void SyrupProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", currentPresetName_, nullptr);

    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SyrupProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    currentPresetName_ = state.getProperty ("presetName").toString();
    apvts.replaceState (state);
}

// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SyrupProcessor();
}