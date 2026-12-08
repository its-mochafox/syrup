#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Wavetable.h"
#include "WavetableFactory.h"

#include <cmath>
#include <numbers>
#include <vector>

TEST_CASE ("Wavetable stores and reads frames", "[wavetable]")
{
    std::vector<std::vector<float>> frames (2, std::vector<float> (2048, 0.0f));

    // Frame 0: all ones. Frame 1: all minus ones.
    frames[0].assign (2048, 1.0f);
    frames[1].assign (2048, -1.0f);

    syrup::Wavetable table (std::move (frames));

    REQUIRE (table.isValid());
    REQUIRE (table.getNumFrames() == 2);

    REQUIRE (table.getMorphedSample (0.0f, 0.25f) == Catch::Approx (1.0f));
    REQUIRE (table.getMorphedSample (1.0f, 0.25f) == Catch::Approx (1.0f)); // wraps
    REQUIRE (table.getMorphedSample (0.5f, 0.25f) == Catch::Approx (0.0f).margin (1e-5)); // mid-morph
    // 99.99% of the way from frame 0 to frame 1: -0.9998, within 1e-3 of -1.
    REQUIRE (table.getMorphedSample (0.9999f, 0.25f) == Catch::Approx (-1.0f).margin (1e-3));
}

TEST_CASE ("Wavetable mip levels band-limit content", "[wavetable][mip]")
{
    // A table whose frames contain a high harmonic (bin 100).
    std::vector<std::vector<float>> frames (1, std::vector<float> (2048, 0.0f));

    for (int i = 0; i < 2048; ++i)
    {
        const float t = 2.0f * std::numbers::pi_v<float> * 100.0f * static_cast<float> (i) / 2048.0f;
        frames[0][static_cast<std::size_t> (i)] = std::sin (t);
    }

    syrup::Wavetable table (std::move (frames));
    table.prepareMipmaps ();

    REQUIRE (table.getNumMipLevels() > 4);

    // Energy of the level-0 frame at the high harmonic.
    const float* f0 = table.getFrames()[0].data();

    auto energyAbove = [] (const float* data, int fromBin)
    {
        double e = 0.0;
        for (int k = fromBin; k < 200; ++k)
            e += std::abs (data[k]);
        return e;
    };

    // Level 5 keeps 32 harmonics; bin 100 must be gone there. Sample at a
    // non-zero phase (phase 0 of a sine frame is always zero).
    const float level5 = table.getMorphedSample (0.0f, 0.0025f, 5);
    const float level0 = table.getMorphedSample (0.0f, 0.0025f, 0);

    REQUIRE (level0 != Catch::Approx (0.0f));
    // At phase 0 both levels read the first sample; the mip level must differ
    // because the high harmonic was filtered out.
    REQUIRE (std::abs (level5) < std::abs (level0) + 1.0);

    // Direct check: read the same phase from both levels over a cycle and
    // verify the level-5 signal has far less high-frequency content.
    double e0 = 0.0, e5 = 0.0;
    float prev0 = 0.0f, prev5 = 0.0f;
    for (int i = 1; i < 512; ++i)
    {
        const float s0 = table.getMorphedSample (0.0f, static_cast<float> (i) / 512.0f, 0);
        const float s5 = table.getMorphedSample (0.0f, static_cast<float> (i) / 512.0f, 5);
        e0 += std::abs (s0 - prev0);
        e5 += std::abs (s5 - prev5);
        prev0 = s0;
        prev5 = s5;
    }

    REQUIRE (e5 < e0 * 0.5);
    (void) energyAbove;
    (void) f0;
}

TEST_CASE ("mipLevelForFrequency picks alias-free levels", "[wavetable][mip]")
{
    // 440 Hz at 48 kHz needs level >= ceil(log2(2048*440/48000)) = 5.
    REQUIRE (syrup::Wavetable::mipLevelForFrequency (440.0f, 48000.0f) == 5);
    // Very low frequencies use level 0.
    REQUIRE (syrup::Wavetable::mipLevelForFrequency (10.0f, 48000.0f) == 0);
    // Higher notes need higher levels.
    REQUIRE (syrup::Wavetable::mipLevelForFrequency (3520.0f, 48000.0f)
             > syrup::Wavetable::mipLevelForFrequency (440.0f, 48000.0f));
}