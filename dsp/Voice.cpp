#include "Voice.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace syrup
{

namespace
{
constexpr float kPitchBendRangeSemitones = 2.0f;
constexpr float kFilterEnvOctaveScale = 6.0f; // cutoff mod: ±6 octaves at full amount
constexpr float kPiOver4 = 0.78539816339744830961f;

float clamp01 (float x) noexcept { return std::clamp (x, 0.0f, 1.0f); }

bool unisonSettingsEqual (const UnisonSettings& a, const UnisonSettings& b)
{
    return a.voiceCount == b.voiceCount && a.detuneCents == b.detuneCents && a.spread == b.spread
        && a.blend == b.blend && a.randomPhase == b.randomPhase;
}
} // namespace

void Voice::prepare (double sampleRateHz)
{
    sampleRate = sampleRateHz;

    for (auto& env : envelopes)
        env.prepare (sampleRate);

    ampEnv.prepare (sampleRate);
    ampEnv.setSettings ({ 0.005f, 0.0f, 1.0f, 0.08f, false });

    for (auto& lfo : lfos)
        lfo.prepare (sampleRate);

    sub_.prepare (sampleRate);
    noise_.prepare (sampleRate);
    filterL_.prepare (sampleRate);
    filterR_.prepare (sampleRate);
}

void Voice::rebuildUnison (const VoiceSettings& settings, std::uint32_t rngSeed)
{
    auto buildBank = [this, rngSeed] (const UnisonSettings& u,
                                      const Wavetable* table,
                                      float coarse,
                                      float fine,
                                      std::vector<UnisonVoice>& bank) mutable
    {
        const int count = std::clamp (u.voiceCount, 1, 16);
        bank.resize (static_cast<std::size_t> (count));

        for (int i = 0; i < count; ++i)
        {
            auto& v = bank[static_cast<std::size_t> (i)];

            // Even spread pattern across [-1, 1].
            const float pattern = count == 1 ? 0.0f
                                             : (2.0f * static_cast<float> (i) / static_cast<float> (count - 1) - 1.0f);

            v.detuneRatio = std::pow (2.0f, (u.detuneCents * pattern) / 1200.0f);

            const float pan = u.spread * u.blend * pattern;
            const float angle = (pan + 1.0f) * kPiOver4;
            const float gain = 1.0f / std::sqrt (static_cast<float> (count));
            v.gainL = std::cos (angle) * gain;
            v.gainR = std::sin (angle) * gain;

            v.oscA.prepare (sampleRate);
            v.oscA.setTable (table);
            v.oscA.setTuning (coarse, fine);
            v.oscB.prepare (sampleRate);
            v.oscB.setTable (table);
            v.oscB.setTuning (coarse, fine);

            if (u.randomPhase)
            {
                rngSeed ^= rngSeed << 13;
                rngSeed ^= rngSeed >> 17;
                rngSeed ^= rngSeed << 5;
                const float phase = static_cast<float> (rngSeed & 0xffffff) / 16777216.0f;
                v.oscA.trigger (phase);
                v.oscB.trigger (phase);
            }
        }
    };

    buildBank (settings.unisonA, settings.tableA, settings.coarseA, settings.fineA, unisonA_);
    buildBank (settings.unisonB, settings.tableB, settings.coarseB, settings.fineB, unisonB_);
}

void Voice::noteOn (float frequencyHz, float velocity01, bool retriggerEnvelopes)
{
    gateOn = true;
    frequency = frequencyHz;
    velocity = velocity01;

    if (retriggerEnvelopes)
    {
        for (auto& env : envelopes)
            env.noteOn (true);

        for (auto& lfo : lfos)
            lfo.trigger ();
    }

    ampEnv.noteOn (retriggerEnvelopes);

    if (! retriggerEnvelopes)
        return;

    // Random-phase unison voices get fresh phases on every note.
    for (auto* bank : { &unisonA_, &unisonB_ })
    {
        for (auto& v : *bank)
        {
            rngState ^= rngState << 13;
            rngState ^= rngState >> 17;
            rngState ^= rngState << 5;
            const float phase = static_cast<float> (rngState & 0xffffff) / 16777216.0f;
            v.oscA.trigger (phase);
            v.oscB.trigger (phase);
        }
    }
}

void Voice::noteOff ()
{
    gateOn = false;

    for (auto& env : envelopes)
        env.noteOff ();

    ampEnv.noteOff ();
}

void Voice::startGlide (float fromFrequencyHz, float glideTimeSeconds)
{
    if (glideTimeSeconds <= 0.0f || fromFrequencyHz <= 0.0f)
        return;

    gliding = true;
    glideFrom = fromFrequencyHz;
    glideTarget = frequency;
    glideTotalSamples = static_cast<double> (glideTimeSeconds) * sampleRate;
    glideSamplesRemaining = glideTotalSamples;
}

void Voice::render (float* outL,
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
                    std::uint64_t counter)
{
    startCounter = counter;

    modEngine.setSlots (slots);

    ModBlockContext ctx;
    ctx.macros = macros;
    ctx.numMacros = numMacros;
    ctx.modWheel = modWheel;
    ctx.pitchBend = pitchBend;
    ctx.aftertouch = aftertouch;
    ctx.velocity = velocity;
    ctx.keyfollow = keyfollowNorm;

    // Envelope / LFO settings may have changed (host automation).
    for (int i = 0; i < 4; ++i)
    {
        envelopes[static_cast<std::size_t> (i)].setSettings (settings.envelopeSettings[static_cast<std::size_t> (i)]);
        lfos[static_cast<std::size_t> (i)].setSettings (settings.lfoSettings[static_cast<std::size_t> (i)]);
    }

    modEngine.prepareBlock (ctx);

    // Rebuild the unison stacks when their settings changed.
    const bool unisonChanged = ! unisonBuilt
        || ! unisonSettingsEqual (settings.unisonA, cachedUnisonA)
        || ! unisonSettingsEqual (settings.unisonB, cachedUnisonB)
        || settings.tableA != cachedTableA || settings.tableB != cachedTableB
        || settings.coarseA != cachedCoarseA || settings.fineA != cachedFineA
        || settings.coarseB != cachedCoarseB || settings.fineB != cachedFineB;

    if (unisonChanged)
    {
        rebuildUnison (settings, rngState);
        cachedUnisonA = settings.unisonA;
        cachedUnisonB = settings.unisonB;
        cachedTableA = settings.tableA;
        cachedTableB = settings.tableB;
        cachedCoarseA = settings.coarseA;
        cachedFineA = settings.fineA;
        cachedCoarseB = settings.coarseB;
        cachedFineB = settings.fineB;
        unisonBuilt = true;
    }

    const float bendCoef = static_cast<float> (1.0 - std::exp (-1.0 / (0.005 * static_cast<float> (sampleRate))));
    const float tuneRatio = std::pow (2.0f, settings.tuneCents / 1200.0f);

    for (int i = 0; i < numSamples; ++i)
    {
        // Per-sample modulation sources.
        for (int e = 0; e < 4; ++e)
            ctx.envelopeValues[static_cast<std::size_t> (e)] = envelopes[static_cast<std::size_t> (e)].processSample ();

        for (int l = 0; l < 4; ++l)
            ctx.lfoValues[static_cast<std::size_t> (l)] = lfos[static_cast<std::size_t> (l)].processSample ();

        const float ampValue = ampEnv.processSample ();

        // ---- Pitch --------------------------------------------------------
        float baseFreq = frequency * tuneRatio;

        if (gliding)
        {
            glideSamplesRemaining -= 1.0;
            double t = 1.0 - glideSamplesRemaining / glideTotalSamples;
            t = std::clamp (t, 0.0, 1.0);
            baseFreq = glideFrom * static_cast<float> (std::pow (static_cast<double> (glideTarget)
                                                                  / static_cast<double> (glideFrom), t));
            if (glideSamplesRemaining <= 0.0)
                gliding = false;
        }

        bendSmoothed += (pitchBend - bendSmoothed) * bendCoef;
        const float bendRatio = std::pow (2.0f, bendSmoothed * kPitchBendRangeSemitones / 12.0f);

        float f = baseFreq * bendRatio;

        // ---- Modulated parameters -----------------------------------------
        const float wtPosA = std::clamp (modEngine.applyTo (ModDestination::OscAWtPosition, settings.wtPositionA, ctx),
                                         0.0f, 1.0f);
        const float coarseA = modEngine.applyTo (ModDestination::OscACoarse, settings.coarseA, ctx);
        const float levelA = clamp01 (modEngine.applyTo (ModDestination::OscALevel, settings.levelA, ctx));

        const float wtPosB = std::clamp (modEngine.applyTo (ModDestination::OscBWtPosition, settings.wtPositionB, ctx),
                                         0.0f, 1.0f);
        const float coarseB = modEngine.applyTo (ModDestination::OscBCoarse, settings.coarseB, ctx);
        const float levelB = clamp01 (modEngine.applyTo (ModDestination::OscBLevel, settings.levelB, ctx));

        const float subLevel = clamp01 (modEngine.applyTo (ModDestination::SubLevel, settings.subLevel, ctx));
        const float noiseLevel = clamp01 (modEngine.applyTo (ModDestination::NoiseLevel, settings.noiseLevel, ctx));

        const float cutoffOctaves = modEngine.getModSum (ModDestination::FilterCutoff, ctx);
        const float cutoffHz = settings.filterCutoffHz * std::pow (2.0f, cutoffOctaves * kFilterEnvOctaveScale);
        const float resonance = clamp01 (modEngine.applyTo (ModDestination::FilterResonance,
                                                            settings.filterResonance, ctx));

        const float ampLevelMod = clamp01 (modEngine.applyTo (ModDestination::AmpLevel, settings.ampLevel, ctx));
        const float panMod = std::clamp (modEngine.applyTo (ModDestination::Pan, settings.pan, ctx), -1.0f, 1.0f);

        const float unisonDetuneCents = modEngine.getModSum (ModDestination::UnisonDetune, ctx);
        if (unisonDetuneCents != 0.0f)
            f *= std::pow (2.0f, unisonDetuneCents / 1200.0f);

        // ---- Oscillators ---------------------------------------------------
        float mixAL = 0.0f, mixAR = 0.0f, mixBL = 0.0f, mixBR = 0.0f;

        for (auto& v : unisonA_)
        {
            v.oscA.setPosition (wtPosA);
            v.oscA.setTuning (coarseA, settings.fineA);
            const float s = v.oscA.processSample (f * v.detuneRatio);
            mixAL += s * v.gainL;
            mixAR += s * v.gainR;
        }

        for (auto& v : unisonB_)
        {
            v.oscB.setPosition (wtPosB);
            v.oscB.setTuning (coarseB, settings.fineB);
            const float s = v.oscB.processSample (f * v.detuneRatio);
            mixBL += s * v.gainL;
            mixBR += s * v.gainR;
        }

        float mixL = mixAL * levelA + mixBL * levelB;
        float mixR = mixAR * levelA + mixBR * levelB;

        // Sub + noise are centre-panned and not part of the unison spread.
        if (settings.subEnabled && subLevel > 0.0f)
        {
            const float s = sub_.processSample (f * std::pow (2.0f, settings.subOctave)) * subLevel;
            mixL += s;
            mixR += s;
        }

        if (settings.noiseEnabled && noiseLevel > 0.0f)
        {
            noise_.setColour (settings.noiseColour);
            const float s = noise_.processSample () * noiseLevel;
            mixL += s;
            mixR += s;
        }

        // ---- Filter ---------------------------------------------------------
        if (settings.filterEnabled)
        {
            const Filter::Parameters fp { settings.filterType,
                                          cutoffHz,
                                          resonance,
                                          settings.filterDrive,
                                          settings.filterLadder };
            filterL_.setParameters (fp);
            filterR_.setParameters (fp);

            mixL = filterL_.processSample (mixL);
            mixR = filterR_.processSample (mixR);
        }

        // ---- Amp + pan ------------------------------------------------------
        const float panAngle = (panMod + 1.0f) * kPiOver4;
        const float gL = std::cos (panAngle);
        const float gR = std::sin (panAngle);

        outL[static_cast<std::size_t> (i)] += mixL * ampValue * ampLevelMod * gL;
        outR[static_cast<std::size_t> (i)] += mixR * ampValue * ampLevelMod * gR;
    }
}

} // namespace syrup