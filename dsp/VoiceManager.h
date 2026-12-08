#pragma once

#include "Voice.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

namespace syrup
{

enum class KeyboardMode
{
    Poly,
    Mono,
    Legato
};

/** Polyphonic voice manager: note routing, mono/legato with glide,
    voice stealing and per-block rendering of all active voices.
*/
class VoiceManager
{
public:
    void prepare (double sampleRateHz);

    void setKeyboardMode (KeyboardMode mode) noexcept { keyboardMode = mode; }
    void setMaxPolyphony (int maxVoices) noexcept { maxPolyphony = std::clamp (maxVoices, 1, 16); }
    void setGlideEnabled (bool enabled) noexcept { glideEnabled = enabled; }
    void setGlideTime (float seconds) noexcept { glideTime = std::max (0.0f, seconds); }

    void setPitchBend (float bend01) noexcept; // 0..1, 0.5 = centre
    void setModWheel (float wheel01) noexcept;
    void setAftertouch (float pressure01) noexcept;

    void noteOn (int midiNote, float velocity01);
    void noteOff (int midiNote);
    void allNotesOff ();

    void render (float* outL,
                 float* outR,
                 int numSamples,
                 const VoiceSettings& settings,
                 const std::vector<ModSlot>& slots,
                 const float* macros,
                 int numMacros);

    int getActiveVoiceCount() const noexcept { return static_cast<int> (voices_.size()); }

private:
    struct ActiveVoice
    {
        std::unique_ptr<Voice> voice;
        int midiNote = -1;
        float frequency = 440.0f;
    };

    static float midiNoteToFrequency (int midiNote);
    int stealVoiceIndex() const;

    double sampleRate = 44100.0;
    KeyboardMode keyboardMode = KeyboardMode::Poly;
    int maxPolyphony = 8;
    bool glideEnabled = false;
    float glideTime = 0.1f;

    float pitchBend = 0.5f;
    float modWheel = 0.0f;
    float aftertouch = 0.0f;

    std::vector<ActiveVoice> voices_;
    std::uint64_t blockCounter = 0;
};

} // namespace syrup