#pragma once

#include <cstdint>

namespace syrup
{

enum class LfoShape
{
    Sine,
    Triangle,
    Sawtooth,
    Square,
    SampleAndHold,
    SmoothRandom
};

struct LfoSettings
{
    float rateHz = 1.0f;
    float phase01 = 0.0f;
    LfoShape shape = LfoShape::Sine;
};

/** Per-sample LFO outputting -1..1 (SampleAndHold outputs stepped values). */
class Lfo
{
public:
    void prepare (double sampleRateHz) noexcept { sampleRate = sampleRateHz; }
    void setSettings (const LfoSettings& s) noexcept { settings = s; }

    /** Resets the phase (note trigger). */
    void trigger ();

    float processSample ();

private:
    double sampleRate = 44100.0;
    LfoSettings settings;
    double phase = 0.0;
    std::uint32_t rngState = 0x9e3779b9;
    float holdValue = 0.0f;
    float smoothRandomState = 0.0f;
};

} // namespace syrup