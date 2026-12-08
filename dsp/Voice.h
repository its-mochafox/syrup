#pragma once

#include "Envelope.h"
#include "Filter.h"
#include "Lfo.h"
#include "Modulation.h"
#include "Oscillator.h"
#include "Wavetable.h"

#include <cstdint>
#include <vector>

namespace syrup
{

struct UnisonSettings
{
    int voiceCount = 1;        // 1..16
    float detuneCents = 0.0f;  // maximum detune spread across the stack
    float spread = 0.0f;       // 0..1 stereo spread
    float blend = 0.0f;        // 0..1, scales the spread (0 = mono)
    bool randomPhase = false;
};

struct VoiceSettings
{
    // Oscillator A
    const Wavetable* tableA = nullptr;
    float wtPositionA = 0.5f;
    float coarseA = 0.0f;   // semitones
    float fineA = 0.0f;     // cents
    float levelA = 1.0f;
    UnisonSettings unisonA;

    // Oscillator B
    const Wavetable* tableB = nullptr;
    float wtPositionB = 0.5f;
    float coarseB = 0.0f;
    float fineB = 0.0f;
    float levelB = 1.0f;
    UnisonSettings unisonB;

    // Sub oscillator
    bool subEnabled = false;
    float subOctave = -1.0f; // in octaves below the played note (-2..0)
    float subLevel = 0.0f;

    // Noise oscillator
    bool noiseEnabled = false;
    float noiseLevel = 0.0f;
    float noiseColour = 0.0f; // 0 white .. 1 pink

    // Filter
    bool filterEnabled = true;
    FilterType filterType = FilterType::Lowpass;
    float filterCutoffHz = 10000.0f;
    float filterResonance = 0.0f;
    float filterDrive = 0.0f;
    bool filterLadder = false;

    // Output
    float ampLevel = 1.0f;
    float pan = 0.0f; // -1..1

    // Master
    float tuneCents = 0.0f;

    // Modulation sources
    AdsrSettings envelopeSettings[4];
    LfoSettings lfoSettings[4];
};

/** One fully-featured synth voice: two unison wavetable oscillator banks,
    sub + noise oscillators, stereo filter pair, four envelopes, four LFOs,
    an internal amp envelope and a mod matrix instance.
*/
class Voice
{
public:
    void prepare (double sampleRateHz);

    void noteOn (float frequencyHz, float velocity01, bool retriggerEnvelopes = true);
    void noteOff ();

    /** Starts a portamento from a previous pitch over glideTime seconds. */
    void startGlide (float fromFrequencyHz, float glideTimeSeconds);

    bool isGateOn() const noexcept { return gateOn; }
    bool isFinished() const noexcept { return ! gateOn && ampEnv.isFinished(); }
    std::uint64_t getStartCounter() const noexcept { return startCounter; }

    void render (float* outL,
                 float* outR,
                 int numSamples,
                 const VoiceSettings& settings,
                 const std::vector<ModSlot>& slots,
                 const float* macros,
                 int numMacros,
                 float modWheel,
                 float pitchBend,
                 float aftertouch,
                 float keyfollowNorm,
                 std::uint64_t counter);

private:
    struct UnisonVoice
    {
        WavetableOscillator oscA;
        WavetableOscillator oscB;
        float gainL = 1.0f;
        float gainR = 0.0f;
        float detuneRatio = 1.0f;
    };

    void rebuildUnison (const VoiceSettings& settings, std::uint32_t rngSeed);

    double sampleRate = 44100.0;

    std::vector<UnisonVoice> unisonA_;
    std::vector<UnisonVoice> unisonB_;

    SubOscillator sub_;
    NoiseOscillator noise_;

    Filter filterL_, filterR_;

    AdsrEnvelope envelopes[4];
    AdsrEnvelope ampEnv;
    Lfo lfos[4];

    ModEngine modEngine;

    bool gateOn = false;
    float frequency = 440.0f;
    float velocity = 1.0f;
    std::uint64_t startCounter = 0;

    // Glide state
    bool gliding = false;
    float glideFrom = 440.0f;
    float glideTarget = 440.0f;
    double glideSamplesRemaining = 0.0;
    double glideTotalSamples = 0.0;

    // Smoothed pitch bend
    float bendSmoothed = 0.0f;

    // Unison rebuild tracking (rebuilt when voice settings change)
    UnisonSettings cachedUnisonA, cachedUnisonB;
    const Wavetable* cachedTableA = nullptr;
    const Wavetable* cachedTableB = nullptr;
    float cachedCoarseA = 0.0f, cachedFineA = 0.0f;
    float cachedCoarseB = 0.0f, cachedFineB = 0.0f;
    bool unisonBuilt = false;

    std::uint32_t rngState = 0x2545f491;
};

} // namespace syrup