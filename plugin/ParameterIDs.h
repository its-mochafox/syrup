#pragma once

#include <juce_core/juce_core.h>

namespace syrup::params
{

// ---------------------------------------------------------------------------
// Parameter identifiers shared between the processor, the editor and the UI.
// ---------------------------------------------------------------------------

inline constexpr auto tune = "tune";

inline constexpr auto oscATable = "oscA.table";
inline constexpr auto oscAPosition = "oscA.position";
inline constexpr auto oscACoarse = "oscA.coarse";
inline constexpr auto oscAFine = "oscA.fine";
inline constexpr auto oscALevel = "oscA.level";
inline constexpr auto oscAUnisonCount = "oscA.unison.count";
inline constexpr auto oscAUnisonDetune = "oscA.unison.detune";
inline constexpr auto oscAUnisonSpread = "oscA.unison.spread";
inline constexpr auto oscAUnisonBlend = "oscA.unison.blend";
inline constexpr auto oscARandomPhase = "oscA.unison.randomPhase";

inline constexpr auto oscBTable = "oscB.table";
inline constexpr auto oscBPosition = "oscB.position";
inline constexpr auto oscBCoarse = "oscB.coarse";
inline constexpr auto oscBFine = "oscB.fine";
inline constexpr auto oscBLevel = "oscB.level";
inline constexpr auto oscBUnisonCount = "oscB.unison.count";
inline constexpr auto oscBUnisonDetune = "oscB.unison.detune";
inline constexpr auto oscBUnisonSpread = "oscB.unison.spread";
inline constexpr auto oscBUnisonBlend = "oscB.unison.blend";
inline constexpr auto oscBRandomPhase = "oscB.unison.randomPhase";

inline constexpr auto subEnabled = "sub.enabled";
inline constexpr auto subOctave = "sub.octave";
inline constexpr auto subLevel = "sub.level";

inline constexpr auto noiseEnabled = "noise.enabled";
inline constexpr auto noiseLevel = "noise.level";
inline constexpr auto noiseColour = "noise.color";

inline constexpr auto filterEnabled = "filter.enabled";
inline constexpr auto filterType = "filter.type";
inline constexpr auto filterCutoff = "filter.cutoff";
inline constexpr auto filterResonance = "filter.res";
inline constexpr auto filterDrive = "filter.drive";
inline constexpr auto filterLadder = "filter.ladder";

inline constexpr auto voiceMode = "voice.mode";
inline constexpr auto voicePoly = "voice.poly";
inline constexpr auto glideEnabled = "voice.glide.enabled";
inline constexpr auto glideTime = "voice.glide.time";

inline constexpr auto macro1 = "macro1";
inline constexpr auto macro2 = "macro2";
inline constexpr auto macro3 = "macro3";
inline constexpr auto macro4 = "macro4";

constexpr int numModSlots = 16;
constexpr int numEnvelopes = 4;
constexpr int numLfos = 4;
constexpr int numMacros = 4;

inline juce::String modSlotSourceId (int slot) { return juce::String ("mod") + juce::String (slot) + ".source"; }
inline juce::String modSlotDestId (int slot) { return juce::String ("mod") + juce::String (slot) + ".dest"; }
inline juce::String modSlotAmountId (int slot) { return juce::String ("mod") + juce::String (slot) + ".amount"; }
inline juce::String modSlotCurveId (int slot) { return juce::String ("mod") + juce::String (slot) + ".curve"; }

inline juce::String envelopeAttackId (int env) { return juce::String ("env") + juce::String (env + 1) + ".attack"; }
inline juce::String envelopeDecayId (int env) { return juce::String ("env") + juce::String (env + 1) + ".decay"; }
inline juce::String envelopeSustainId (int env) { return juce::String ("env") + juce::String (env + 1) + ".sustain"; }
inline juce::String envelopeReleaseId (int env) { return juce::String ("env") + juce::String (env + 1) + ".release"; }

inline juce::String lfoRateId (int lfo) { return juce::String ("lfo") + juce::String (lfo + 1) + ".rate"; }
inline juce::String lfoShapeId (int lfo) { return juce::String ("lfo") + juce::String (lfo + 1) + ".shape"; }

inline juce::String macroId (int macro) { return juce::String ("macro") + juce::String (macro + 1); }

// ---------------------------------------------------------------------------
// Choice lists. Order must match the DSP enums.
// ---------------------------------------------------------------------------

inline const juce::StringArray& tableChoices()
{
    static const juce::StringArray choices { "Off", "Sine", "Shape Morph", "PWM Sweep",
                                             "Saw Stack", "Formant", "Analog", "Vowel", "Phase" };
    return choices;
}

inline const juce::StringArray& filterTypeChoices()
{
    static const juce::StringArray choices { "LP", "HP", "BP", "Notch" };
    return choices;
}

inline const juce::StringArray& lfoShapeChoices()
{
    static const juce::StringArray choices { "Sine", "Tri", "Saw", "Square", "S&H", "Smooth" };
    return choices;
}

inline const juce::StringArray& modSourceChoices()
{
    static const juce::StringArray choices { "Off", "Mod Wheel", "Pitch Bend", "Aftertouch", "Velocity",
                                             "Keyfollow", "Env 1", "Env 2", "Env 3", "Env 4",
                                             "LFO 1", "LFO 2", "LFO 3", "LFO 4",
                                             "Macro 1", "Macro 2", "Macro 3", "Macro 4" };
    return choices;
}

inline const juce::StringArray& modDestChoices()
{
    static const juce::StringArray choices { "Osc A WT Pos", "Osc A Coarse", "Osc A Level",
                                             "Osc B WT Pos", "Osc B Coarse", "Osc B Level",
                                             "Sub Level", "Noise Level", "Filter Cutoff", "Filter Res",
                                             "Amp Level", "Pan", "Unison Detune" };
    return choices;
}

inline const juce::StringArray& keyboardModeChoices()
{
    static const juce::StringArray choices { "Poly", "Mono", "Legato" };
    return choices;
}

} // namespace syrup::params