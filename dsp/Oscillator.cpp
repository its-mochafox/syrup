#include "Oscillator.h"

#include <cmath>
#include <numbers>

namespace syrup
{

float WavetableOscillator::processSample (float frequencyHz)
{
    if (table == nullptr || ! table->isValid())
        return 0.0f;

    const float cents = coarse * 100.0f + fine;
    const float frequency = frequencyHz * std::pow (2.0f, cents / 1200.0f);

    const int mipLevel = Wavetable::mipLevelForFrequency (frequency, static_cast<float> (sampleRate));

    phase += static_cast<double> (frequency) / sampleRate;
    phase -= std::floor (phase);

    return table->getMorphedSample (position, static_cast<float> (phase), mipLevel);
}

float SubOscillator::processSample (float frequencyHz)
{
    phase += static_cast<double> (frequencyHz) / sampleRate;
    phase -= std::floor (phase);

    const float p = static_cast<float> (phase);

    switch (shape)
    {
        case Shape::Triangle:
            return p < 0.5f ? (-1.0f + 4.0f * p) : (3.0f - 4.0f * p);
        case Shape::Square:
            return p < 0.5f ? 1.0f : -1.0f;
        case Shape::Sine:
        default:
            return std::sin (2.0f * std::numbers::pi_v<float> * p);
    }
}

float NoiseOscillator::processSample ()
{
    // xorshift32
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;

    const float white = static_cast<float> (static_cast<std::int32_t> (state)) / 2147483648.0f;

    // One-pole low-pass around 1 kHz gives a pink-ish tilt.
    const float a = static_cast<float> (1.0 - std::exp (-2.0f * std::numbers::pi_v<float> * 1000.0f
                                                        / static_cast<float> (sampleRate)));
    pinkState += a * (white - pinkState);

    return white + (pinkState - white) * colour;
}

} // namespace syrup