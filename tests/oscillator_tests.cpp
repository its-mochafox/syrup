#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Oscillator.h"
#include "WavetableFactory.h"

#include <cmath>
#include <vector>

namespace
{
// Renders one cycle-worth of samples and returns them.
std::vector<float> renderCycle (syrup::WavetableOscillator& osc, float freq, int samples)
{
    std::vector<float> out (static_cast<std::size_t> (samples));
    for (int i = 0; i < samples; ++i)
        out[static_cast<std::size_t> (i)] = osc.processSample (freq);
    return out;
}

double dominantFrequency (const std::vector<float>& samples, double sampleRate)
{
    // Crude zero-crossing rate estimate on the positive-going crossings.
    int crossings = 0;
    for (std::size_t i = 1; i < samples.size (); ++i)
        if (samples[i - 1] < 0.0f && samples[i] >= 0.0f)
            ++crossings;

    const double seconds = static_cast<double> (samples.size ()) / sampleRate;
    return crossings / seconds;
}
} // namespace

TEST_CASE ("WavetableOscillator plays at the requested frequency", "[osc]")
{
    auto table = syrup::makeSineTable (1);

    syrup::WavetableOscillator osc;
    osc.prepare (48000.0);
    osc.setTable (&table);
    osc.trigger (0.0f);

    // One full second: zero-crossing counts can be off by one at the window
    // edges, which a longer window keeps well inside the tolerance.
    auto samples = renderCycle (osc, 440.0f, 48000);
    const double measured = dominantFrequency (samples, 48000.0);

    REQUIRE (measured == Catch::Approx (440.0).margin (5.0));
}

TEST_CASE ("WavetableOscillator coarse and fine tuning", "[osc]")
{
    auto table = syrup::makeSineTable (1);

    syrup::WavetableOscillator osc;
    osc.prepare (48000.0);
    osc.setTable (&table);
    osc.trigger (0.0f);
    osc.setTuning (12.0f, 0.0f); // one octave up

    auto samples = renderCycle (osc, 440.0f, 48000);
    REQUIRE (dominantFrequency (samples, 48000.0) == Catch::Approx (880.0).margin (10.0));
}

TEST_CASE ("WavetableOscillator outputs silence without a table", "[osc]")
{
    syrup::WavetableOscillator osc;
    osc.prepare (48000.0);
    REQUIRE (osc.processSample (440.0f) == Catch::Approx (0.0f));
}

TEST_CASE ("SubOscillator produces bounded output", "[osc][sub]")
{
    syrup::SubOscillator sub;
    sub.prepare (48000.0);
    sub.setShape (syrup::SubOscillator::Shape::Triangle);

    for (int i = 0; i < 1000; ++i)
    {
        const float s = sub.processSample (110.0f);
        REQUIRE (s >= -1.0f - 1e-5f);
        REQUIRE (s <= 1.0f + 1e-5f);
    }
}

TEST_CASE ("NoiseOscillator produces bounded output", "[osc][noise]")
{
    syrup::NoiseOscillator noise;
    noise.prepare (48000.0);
    noise.setColour (0.5f);

    bool anyNonZero = false;
    for (int i = 0; i < 1000; ++i)
    {
        const float s = noise.processSample ();
        REQUIRE (std::abs (s) <= 1.0f + 1e-4f);
        anyNonZero = anyNonZero || s != 0.0f;
    }

    REQUIRE (anyNonZero);
}