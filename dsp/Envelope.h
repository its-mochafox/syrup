#pragma once

namespace syrup
{

struct AdsrSettings
{
    float attack = 0.01f;  // seconds
    float decay = 0.1f;    // seconds
    float sustain = 0.7f;  // 0..1
    float release = 0.3f;  // seconds
    bool loop = false;     // loop attack..sustain like an LFO
};

/** Per-sample ADSR envelope with exponential decay/release slopes. */
class AdsrEnvelope
{
public:
    void prepare (double sampleRateHz) noexcept { sampleRate = sampleRateHz; }
    void setSettings (const AdsrSettings& s) noexcept { settings = s; }

    /** Starts (or retriggers) the envelope. */
    void noteOn (bool retrigger = true);
    void noteOff () noexcept { if (stage != Stage::Idle) stage = Stage::Release; }

    float processSample ();

    float getValue() const noexcept { return value; }
    bool isIdle() const noexcept { return stage == Stage::Idle; }
    bool isFinished() const noexcept { return stage == Stage::Idle || (stage == Stage::Release && value < 1e-4f); }
    bool isActive() const noexcept { return stage != Stage::Idle; }

private:
    enum class Stage
    {
        Idle,
        Attack,
        Decay,
        Sustain,
        Release
    };

    double sampleRate = 44100.0;
    AdsrSettings settings;
    Stage stage = Stage::Idle;
    float value = 0.0f;
};

} // namespace syrup