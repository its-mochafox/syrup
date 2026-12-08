#include "Modulation.h"

#include <cmath>

namespace syrup
{

float ModEngine::getSourceValue (ModSource source, const ModBlockContext& ctx) const
{
    switch (source)
    {
        case ModSource::Off:            return 0.0f;
        case ModSource::ModWheel:       return ctx.modWheel;
        case ModSource::PitchBend:      return ctx.pitchBend;
        case ModSource::Aftertouch:     return ctx.aftertouch;
        case ModSource::Velocity:       return ctx.velocity;
        case ModSource::Keyfollow:      return ctx.keyfollow;

        case ModSource::Envelope1:
        case ModSource::Envelope2:
        case ModSource::Envelope3:
        case ModSource::Envelope4:
            return ctx.envelopeValues[static_cast<int> (source) - static_cast<int> (ModSource::Envelope1)];

        case ModSource::Lfo1:
        case ModSource::Lfo2:
        case ModSource::Lfo3:
        case ModSource::Lfo4:
            return ctx.lfoValues[static_cast<int> (source) - static_cast<int> (ModSource::Lfo1)];

        case ModSource::Macro1:
        case ModSource::Macro2:
        case ModSource::Macro3:
        case ModSource::Macro4:
        {
            const int index = static_cast<int> (source) - static_cast<int> (ModSource::Macro1);
            return (ctx.macros != nullptr && index < ctx.numMacros) ? ctx.macros[index] : 0.0f;
        }

        case ModSource::Count:
        default:
            return 0.0f;
    }
}

float ModEngine::shapeCurve (float sourceValue, float curve)
{
    // curve < 0 -> step-like response, curve > 0 -> exponential response.
    const float exponent = std::pow (2.0f, curve * 3.0f);
    const float magnitude = std::pow (std::abs (sourceValue), exponent);
    return sourceValue < 0.0f ? -magnitude : magnitude;
}

bool ModEngine::isStaticSource (ModSource source)
{
    return source != ModSource::Envelope1 && source != ModSource::Envelope2
        && source != ModSource::Envelope3 && source != ModSource::Envelope4
        && source != ModSource::Lfo1 && source != ModSource::Lfo2
        && source != ModSource::Lfo3 && source != ModSource::Lfo4;
}

void ModEngine::prepareBlock (const ModBlockContext& ctx)
{
    staticSums_.fill (0.0f);
    dynamicSlots_.clear();

    for (const auto& slot : slots)
    {
        if (! slot.enabled || slot.source == ModSource::Off)
            continue;

        if (isStaticSource (slot.source))
            staticSums_[static_cast<int> (slot.destination)]
                += shapeCurve (getSourceValue (slot.source, ctx), slot.curve) * slot.amount;
        else
            dynamicSlots_.push_back (slot);
    }
}

float ModEngine::getModSum (ModDestination destination, const ModBlockContext& ctx) const
{
    float sum = staticSums_[static_cast<int> (destination)];

    for (const auto& slot : dynamicSlots_)
    {
        if (slot.destination != destination)
            continue;

        sum += shapeCurve (getSourceValue (slot.source, ctx), slot.curve) * slot.amount;
    }

    return sum;
}

float ModEngine::applyTo (ModDestination destination, float base, const ModBlockContext& ctx) const
{
    return base + getModSum (destination, ctx);
}

} // namespace syrup