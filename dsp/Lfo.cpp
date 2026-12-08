#include "Lfo.h"

#include <cmath>
#include <numbers>

namespace syrup
{

void Lfo::trigger ()
{
    phase = settings.phase01 - std::floor (settings.phase01);
}

float Lfo::processSample ()
{
    phase += static_cast<double> (settings.rateHz) / sampleRate;
    phase -= std::floor (phase);

    const float p = static_cast<float> (phase);

    switch (settings.shape)
    {
        case LfoShape::Triangle:
            return p < 0.5f ? (-1.0f + 4.0f * p) : (3.0f - 4.0f * p);

        case LfoShape::Sawtooth:
            return 2.0f * p - 1.0f;

        case LfoShape::Square:
            return p < 0.5f ? 1.0f : -1.0f;

        case LfoShape::SampleAndHold:
        {
            if (p < static_cast<float> (1.0 / sampleRate) * static_cast<float> (settings.rateHz) * 1.5)
            {
                // Near the cycle boundary: pick a new random value.
                rngState ^= rngState << 13;
                rngState ^= rngState >> 17;
                rngState ^= rngState << 5;
                holdValue = static_cast<float> (static_cast<std::int32_t> (rngState)) / 2147483648.0f;
            }
            return holdValue;
        }

        case LfoShape::SmoothRandom:
        {
            if (p < static_cast<float> (1.0 / sampleRate) * static_cast<float> (settings.rateHz) * 1.5)
            {
                rngState ^= rngState << 13;
                rngState ^= rngState >> 17;
                rngState ^= rngState << 5;
                holdValue = static_cast<float> (static_cast<std::int32_t> (rngState)) / 2147483648.0f;
            }
            // Smooth towards the held value.
            smoothRandomState += 0.002f * (holdValue - smoothRandomState);
            return smoothRandomState;
        }

        case LfoShape::Sine:
        default:
            return std::sin (2.0f * std::numbers::pi_v<float> * p);
    }
}

} // namespace syrup