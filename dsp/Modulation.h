#pragma once

#include "Envelope.h"
#include "Lfo.h"

#include <array>
#include <cstdint>
#include <vector>

namespace syrup
{

/** All modulation sources recognised by the mod matrix. */
enum class ModSource : std::uint8_t
{
    Off = 0,
    ModWheel,
    PitchBend,
    Aftertouch,
    Velocity,
    Keyfollow,
    Envelope1,
    Envelope2,
    Envelope3,
    Envelope4,
    Lfo1,
    Lfo2,
    Lfo3,
    Lfo4,
    Macro1,
    Macro2,
    Macro3,
    Macro4,
    Count
};

/** All destinations a modulation slot can target. Values are added to the
    base parameter value (see ModEngine::applyTo). Destinations that are
    frequency-like (filter cutoff) are interpreted in octaves by the voice.
*/
enum class ModDestination : std::uint8_t
{
    OscAWtPosition = 0,
    OscACoarse,
    OscALevel,
    OscBWtPosition,
    OscBCoarse,
    OscBLevel,
    SubLevel,
    NoiseLevel,
    FilterCutoff,
    FilterResonance,
    AmpLevel,
    Pan,
    UnisonDetune,
    Count
};

struct ModSlot
{
    ModSource source = ModSource::Off;
    ModDestination destination = ModDestination::OscAWtPosition;
    float amount = 0.0f;  // -1..1, bipolar
    float curve = 0.0f;   // -1..1, response shaping
    bool enabled = true;
};

/** Values that are constant for the whole block, plus per-sample envelope and
    LFO values computed once per sample by the voice (so that several slots
    sharing one source never evaluate it twice).
*/
struct ModBlockContext
{
    float envelopeValues[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float lfoValues[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

    float modWheel = 0.0f;   // 0..1
    float pitchBend = 0.0f;  // -1..1
    float aftertouch = 0.0f; // 0..1
    float velocity = 0.0f;   // 0..1
    float keyfollow = 0.0f;  // -1..1 (normalised note pitch around C4)
    const float* macros = nullptr;
    int numMacros = 0;
};

/** Evaluates mod matrix slots against a block context.

    Slots whose sources are constant within a block (wheel, bend, macros, ...)
    are folded into per-destination sums once per block by prepareBlock();
    only slots driven by envelopes or LFOs are evaluated per sample.
*/
class ModEngine
{
public:
    void setSlots (std::vector<ModSlot> slotsIn) { slots = std::move (slotsIn); }
    const std::vector<ModSlot>& getSlots() const noexcept { return slots; }

    /** Call once per render block with the block-constant values filled in. */
    void prepareBlock (const ModBlockContext& ctx);

    float getSourceValue (ModSource source, const ModBlockContext& ctx) const;

    /** Sum of all enabled slot contributions targeting destination. */
    float getModSum (ModDestination destination, const ModBlockContext& ctx) const;

    /** Returns base plus the sum of all enabled slots targeting destination. */
    float applyTo (ModDestination destination, float base, const ModBlockContext& ctx) const;

private:
    static float shapeCurve (float sourceValue, float curve);
    static bool isStaticSource (ModSource source);

    std::vector<ModSlot> slots;
    std::vector<ModSlot> dynamicSlots_;
    std::array<float, static_cast<int> (ModDestination::Count)> staticSums_ {};
};

} // namespace syrup