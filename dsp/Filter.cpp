#include "Filter.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace syrup
{

void StateVariableFilter::setParameters (float cutoffHz, float resonance01, FilterType typeIn) noexcept
{
    type = typeIn;

    const float sr = static_cast<float> (sampleRate);
    const float fc = std::clamp (cutoffHz, 10.0f, sr * 0.49f);

    // Prewarped trapezoid integrator coefficient.
    g = std::tan (std::numbers::pi_v<double> * static_cast<double> (fc) / static_cast<double> (sampleRate));

    // resonance 0..1 -> Q 0.5..20
    const float q = 0.5f + std::clamp (resonance01, 0.0f, 1.0f) * 19.5f;
    damping = 1.0 / static_cast<double> (q);
}

float StateVariableFilter::processSample (float input)
{
    const double x = static_cast<double> (input);

    // hp = x - lp - d*bp  (using delayed states to avoid the algebraic loop)
    const double hp = x - lpPrev - damping * bpPrev;
    const double bp = bpPrev + g * (hp + hpPrev);
    const double lp = lpPrev + g * (bp + bpPrev);

    hpPrev = hp;
    bpPrev = bp;
    lpPrev = lp;

    switch (type)
    {
        case FilterType::Highpass:  return static_cast<float> (hp);
        case FilterType::Bandpass:  return static_cast<float> (bp);
        case FilterType::Notch:     return static_cast<float> (lp + hp);
        case FilterType::Lowpass:
        default:                    return static_cast<float> (lp);
    }
}

void LadderFilter::setParameters (float cutoffHz, float resonance01, float drive01) noexcept
{
    const float sr = static_cast<float> (sampleRate);
    const float fc = std::clamp (cutoffHz, 10.0f, sr * 0.49f);

    a = 1.0f - std::exp (-2.0f * std::numbers::pi_v<float> * fc / sr);
    a = std::clamp (a, 0.0f, 1.0f);

    feedback = std::clamp (resonance01, 0.0f, 1.0f) * 2.4f;
    driveGain = 1.0f + std::clamp (drive01, 0.0f, 1.0f) * 12.0f;
}

float LadderFilter::processSample (float input)
{
    const float driven = std::tanh (input * driveGain);
    const float v = driven - feedback * s3;

    s0 += a * (v - s0);
    s1 += a * (s0 - s1);
    s2 += a * (s1 - s2);
    s3 += a * (s2 - s3);

    return std::tanh (s3 * 1.2f) * 0.9f;
}

void Filter::prepare (double sampleRateHz) noexcept
{
    svf_.prepare (sampleRateHz);
    ladder_.prepare (sampleRateHz);
}

void Filter::setParameters (const Parameters& p) noexcept
{
    params_ = p;
    svf_.setParameters (p.cutoffHz, p.resonance01, p.type);
    ladder_.setParameters (p.cutoffHz, p.resonance01, p.drive01);
    driveGain_ = 1.0f + std::clamp (p.drive01, 0.0f, 1.0f) * 3.0f;
}

float Filter::processSample (float input)
{
    if (params_.useLadder && params_.type == FilterType::Lowpass)
        return ladder_.processSample (input); // ladder applies its own drive + saturation

    return svf_.processSample (input * driveGain_);
}

} // namespace syrup