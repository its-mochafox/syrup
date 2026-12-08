#include "VoiceManager.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace syrup
{

void VoiceManager::prepare (double sampleRateHz)
{
    sampleRate = sampleRateHz;

    for (auto& active : voices_)
        active.voice->prepare (sampleRate);
}

float VoiceManager::midiNoteToFrequency (int midiNote)
{
    return 440.0f * std::pow (2.0f, (static_cast<float> (midiNote) - 69.0f) / 12.0f);
}

void VoiceManager::setPitchBend (float bend01) noexcept
{
    pitchBend = std::clamp (bend01, 0.0f, 1.0f);
}

void VoiceManager::setModWheel (float wheel01) noexcept
{
    modWheel = std::clamp (wheel01, 0.0f, 1.0f);
}

void VoiceManager::setAftertouch (float pressure01) noexcept
{
    aftertouch = std::clamp (pressure01, 0.0f, 1.0f);
}

int VoiceManager::stealVoiceIndex() const
{
    // Prefer the oldest released voice, otherwise the oldest voice overall.
    int best = -1;
    std::uint64_t bestCounter = std::numeric_limits<std::uint64_t>::max();

    for (int i = 0; i < static_cast<int> (voices_.size()); ++i)
    {
        const auto& v = voices_[static_cast<std::size_t> (i)];

        if (v.voice->isGateOn())
            continue;

        if (v.voice->getStartCounter() < bestCounter)
        {
            bestCounter = v.voice->getStartCounter();
            best = i;
        }
    }

    if (best >= 0)
        return best;

    // Everything is still gated: steal the oldest.
    bestCounter = std::numeric_limits<std::uint64_t>::max();
    for (int i = 0; i < static_cast<int> (voices_.size()); ++i)
    {
        if (voices_[static_cast<std::size_t> (i)].voice->getStartCounter() < bestCounter)
        {
            bestCounter = voices_[static_cast<std::size_t> (i)].voice->getStartCounter();
            best = i;
        }
    }

    return best;
}

void VoiceManager::noteOn (int midiNote, float velocity01)
{
    const float frequency = midiNoteToFrequency (midiNote);

    if (keyboardMode != KeyboardMode::Poly)
    {
        // Mono / legato: retune the existing voice with optional glide.
        for (auto& active : voices_)
        {
            if (! active.voice->isGateOn() && active.voice->isFinished())
                continue;

            const bool wasGated = active.voice->isGateOn ();

            if (glideEnabled && wasGated)
                active.voice->startGlide (active.frequency, glideTime);

            active.midiNote = midiNote;
            active.frequency = frequency;
            active.voice->noteOn (frequency, velocity01, keyboardMode != KeyboardMode::Legato || ! wasGated);
            return;
        }
    }

    // Poly (or mono with no active voice): allocate a new voice.
    if (static_cast<int> (voices_.size()) >= maxPolyphony)
    {
        const int victim = stealVoiceIndex ();
        if (victim >= 0)
            voices_.erase (voices_.begin () + victim);
        else
            voices_.pop_back ();
    }

    auto voice = std::make_unique<Voice> ();
    voice->prepare (sampleRate);
    voice->noteOn (frequency, velocity01, true);

    ActiveVoice active;
    active.voice = std::move (voice);
    active.midiNote = midiNote;
    active.frequency = frequency;

    voices_.push_back (std::move (active));
}

void VoiceManager::noteOff (int midiNote)
{
    for (auto& active : voices_)
    {
        if (active.midiNote == midiNote)
            active.voice->noteOff ();
    }
}

void VoiceManager::allNotesOff ()
{
    for (auto& active : voices_)
        active.voice->noteOff ();
}

void VoiceManager::render (float* outL,
                           float* outR,
                           int numSamples,
                           const VoiceSettings& settings,
                           const std::vector<ModSlot>& slots,
                           const float* macros,
                           int numMacros)
{
    std::fill (outL, outL + numSamples, 0.0f);
    std::fill (outR, outR + numSamples, 0.0f);

    const float bendNormalized = (pitchBend - 0.5f) * 2.0f; // -1..1

    for (auto& active : voices_)
    {
        // Keyfollow: normalised note pitch around C4 (midi 60).
        const float keyfollow = std::clamp ((static_cast<float> (active.midiNote) - 60.0f) / 24.0f, -1.0f, 1.0f);

        active.voice->render (outL,
                              outR,
                              numSamples,
                              settings,
                              slots,
                              macros,
                              numMacros,
                              modWheel,
                              bendNormalized,
                              aftertouch,
                              keyfollow,
                              blockCounter);
    }

    // Drop finished voices.
    std::erase_if (voices_, [] (const ActiveVoice& v) { return v.voice->isFinished (); });

    ++blockCounter;
}

} // namespace syrup