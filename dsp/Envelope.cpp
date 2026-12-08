#include "Envelope.h"

#include <algorithm>
#include <cmath>

namespace syrup
{

void AdsrEnvelope::noteOn (bool retrigger)
{
    if (! retrigger && stage != Stage::Idle)
        return; // legato-style: keep the current contour

    stage = Stage::Attack;
    value = 0.0f;
}

float AdsrEnvelope::processSample ()
{
    const float sr = static_cast<float> (sampleRate);

    switch (stage)
    {
        case Stage::Idle:
            return value;

        case Stage::Attack:
        {
            const float step = 1.0f / std::max (1.0f, settings.attack * sr);
            value += step;
            if (value >= 1.0f)
            {
                value = 1.0f;
                stage = Stage::Decay;
            }
            return value;
        }

        case Stage::Decay:
        {
            const float tau = std::max (1.0f / sr, settings.decay / 3.0f);
            const float coef = std::exp (-1.0f / (tau * sr));
            value = settings.sustain + (value - settings.sustain) * coef;
            if (std::abs (value - settings.sustain) < 1e-4f)
            {
                value = settings.sustain;
                stage = Stage::Sustain;
            }
            return value;
        }

        case Stage::Sustain:
            if (settings.loop)
            {
                stage = Stage::Attack;
                value = 0.0f;
            }
            return value;

        case Stage::Release:
        {
            const float tau = std::max (1.0f / sr, settings.release / 3.0f);
            const float coef = std::exp (-1.0f / (tau * sr));
            value *= coef;
            if (value < 1e-4f)
            {
                value = 0.0f;
                stage = Stage::Idle;
            }
            return value;
        }
    }

    return value;
}

} // namespace syrup