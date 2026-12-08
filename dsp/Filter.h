#pragma once

namespace syrup
{

enum class FilterType
{
    Lowpass,
    Highpass,
    Bandpass,
    Notch
};

/** Trapezoid-integrated state-variable filter (Zavalishin TPT), stable up to
    high resonance. Provides LP / HP / BP / notch outputs.
*/
class StateVariableFilter
{
public:
    void prepare (double sampleRateHz) noexcept { sampleRate = sampleRateHz; }
    void setParameters (float cutoffHz, float resonance01, FilterType typeIn) noexcept;

    float processSample (float input);

private:
    double sampleRate = 44100.0;
    double g = 0.0, damping = 1.0;
    FilterType type = FilterType::Lowpass;
    double hpPrev = 0.0, bpPrev = 0.0, lpPrev = 0.0;
};

/** 4-pole ladder-style low-pass with feedback resonance and tanh saturation. */
class LadderFilter
{
public:
    void prepare (double sampleRateHz) noexcept { sampleRate = sampleRateHz; }
    void setParameters (float cutoffHz, float resonance01, float drive01) noexcept;

    float processSample (float input);

private:
    double sampleRate = 44100.0;
    float a = 0.0f;
    float feedback = 0.0f;
    float driveGain = 1.0f;
    float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
};

/** The voice filter: SVF or ladder model, with pre-filter drive. */
class Filter
{
public:
    struct Parameters
    {
        FilterType type = FilterType::Lowpass;
        float cutoffHz = 10000.0f;
        float resonance01 = 0.0f;
        float drive01 = 0.0f;
        bool useLadder = false;
    };

    void prepare (double sampleRateHz) noexcept;
    void setParameters (const Parameters& p) noexcept;

    float processSample (float input);

private:
    StateVariableFilter svf_;
    LadderFilter ladder_;
    Parameters params_;
    float driveGain_ = 1.0f;
};

} // namespace syrup