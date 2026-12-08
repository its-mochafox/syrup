#include <catch2/catch_test_macros.hpp>

#include "Filter.h"

#include <cmath>
#include <numbers>
#include <vector>

namespace
{
struct RenderResult
{
    double lowEnergy = 0.0;
    double highEnergy = 0.0;
};

RenderResult renderFiltered (const syrup::Filter::Parameters& params, double sampleRate)
{
    // Each frequency gets its own filter instance and pass; feeding both
    // signals through one filter would interleave them and corrupt both
    // measurements.
    auto measure = [&] (double freqHz)
    {
        syrup::Filter filter;
        filter.prepare (sampleRate);
        filter.setParameters (params);

        double energy = 0.0;
        for (int i = 0; i < 20000; ++i)
        {
            const double t = static_cast<double> (i) / sampleRate;
            const float x = static_cast<float> (std::sin (2.0 * std::numbers::pi_v<double> * freqHz * t));
            const float y = filter.processSample (x);

            if (i > 10000) // skip filter settling
                energy += static_cast<double> (y) * y;
        }
        return energy;
    };

    RenderResult result;
    result.lowEnergy = measure (200.0);   // low content
    result.highEnergy = measure (8000.0); // high content
    return result;
}
} // namespace

TEST_CASE ("Lowpass attenuates highs and passes lows", "[filter]")
{
    syrup::Filter::Parameters params;
    params.type = syrup::FilterType::Lowpass;
    params.cutoffHz = 1000.0f;
    params.resonance01 = 0.0f;

    const auto r = renderFiltered (params, 48000.0);

    REQUIRE (r.lowEnergy > r.highEnergy * 10.0);
}

TEST_CASE ("Highpass attenuates lows and passes highs", "[filter]")
{
    syrup::Filter::Parameters params;
    params.type = syrup::FilterType::Highpass;
    params.cutoffHz = 4000.0f;
    params.resonance01 = 0.0f;

    const auto r = renderFiltered (params, 48000.0);

    REQUIRE (r.highEnergy > r.lowEnergy * 10.0);
}

TEST_CASE ("Resonance boosts content near the cutoff", "[filter]")
{
    syrup::Filter::Parameters dry;
    dry.type = syrup::FilterType::Lowpass;
    dry.cutoffHz = 1000.0f;
    dry.resonance01 = 0.0f;

    syrup::Filter::Parameters wet;
    wet.type = syrup::FilterType::Lowpass;
    wet.cutoffHz = 1000.0f;
    wet.resonance01 = 0.9f;

    // Feed a sine slightly above cutoff and compare energies.
    auto measure = [] (const syrup::Filter::Parameters& p)
    {
        syrup::Filter f;
        f.prepare (48000.0);
        f.setParameters (p);

        double energy = 0.0;
        for (int i = 0; i < 40000; ++i)
        {
            const double t = static_cast<double> (i) / 48000.0;
            const float x = static_cast<float> (std::sin (2.0 * std::numbers::pi_v<double> * 1100.0 * t));
            const float y = f.processSample (x);
            if (i > 20000)
                energy += static_cast<double> (y) * y;
        }
        return energy;
    };

    REQUIRE (measure (wet) > measure (dry) * 2.0);
}

TEST_CASE ("Ladder mode stays stable at full resonance", "[filter][ladder]")
{
    syrup::Filter filter;
    syrup::Filter::Parameters params;
    params.type = syrup::FilterType::Lowpass;
    params.cutoffHz = 2000.0f;
    params.resonance01 = 1.0f;
    params.drive01 = 1.0f;
    params.useLadder = true;

    filter.prepare (48000.0);
    filter.setParameters (params);

    double peak = 0.0;
    for (int i = 0; i < 20000; ++i)
    {
        const float x = static_cast<float> (std::sin (0.01 * static_cast<float> (i))) * 2.0f;
        const float y = filter.processSample (x);
        peak = std::max (peak, static_cast<double> (std::abs (y)));
        REQUIRE (std::isfinite (y));
    }

    REQUIRE (peak < 4.0); // bounded, no explosion
}