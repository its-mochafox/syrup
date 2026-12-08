#pragma once

#include "Wavetable.h"

#include <cmath>
#include <cstdint>

namespace syrup
{

/** Band-limited wavetable oscillator with WT position, coarse/fine tuning and
    automatic mip-level selection for anti-aliasing.
*/
class WavetableOscillator
{
public:
    void prepare (double sampleRateHzIn) noexcept { sampleRate = sampleRateHzIn; }
    void setTable (const Wavetable* tableIn) noexcept { table = tableIn; }

    void setPosition (float position01) noexcept { position = position01; }
    void setTuning (float coarseSemitones, float fineCents) noexcept
    {
        coarse = coarseSemitones;
        fine = fineCents;
    }

    /** Resets the phase (used for random-phase unison / retrigger). */
    void trigger (float phase01) noexcept { phase = phase01 - std::floor (phase01); }

    /** Renders one sample at the given fundamental frequency (Hz). */
    float processSample (float frequencyHz);

private:
    const Wavetable* table = nullptr;
    double sampleRate = 44100.0;
    double phase = 0.0; // [0, 1)
    float position = 0.5f;
    float coarse = 0.0f;
    float fine = 0.0f;
};

/** Sub oscillator: sine / triangle / square at a frequency below the main osc. */
class SubOscillator
{
public:
    enum class Shape
    {
        Sine,
        Triangle,
        Square
    };

    void prepare (double sampleRateHzIn) noexcept { sampleRate = sampleRateHzIn; }
    void setShape (Shape s) noexcept { shape = s; }
    void trigger (float phase01) noexcept { phase = phase01 - std::floor (phase01); }

    float processSample (float frequencyHz);

private:
    double sampleRate = 44100.0;
    double phase = 0.0;
    Shape shape = Shape::Sine;
};

/** Noise oscillator with a white -> pink colour control. */
class NoiseOscillator
{
public:
    void prepare (double sampleRateHzIn) noexcept { sampleRate = sampleRateHzIn; }
    /** colour: 0 = white, 1 = pink. */
    void setColour (float colour01) noexcept { colour = colour01; }

    float processSample ();

private:
    std::uint32_t state = 0x1234abcd;
    double sampleRate = 44100.0;
    float colour = 0.0f;
    float pinkState = 0.0f;
};

} // namespace syrup