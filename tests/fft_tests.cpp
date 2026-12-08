#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Fft.h"

#include <cmath>
#include <numbers>
#include <vector>

TEST_CASE ("Fft round-trips a signal", "[fft]")
{
    syrup::Fft fft (2048);

    std::vector<float> re (2048), im (2048, 0.0f);
    for (std::size_t i = 0; i < 2048; ++i)
        re[i] = std::sin (2.0f * std::numbers::pi_v<float> * 8.0f * static_cast<float> (i) / 2048.0f);

    const auto original = re;

    fft.transform (re, im, false);
    fft.transform (re, im, true);

    for (std::size_t i = 0; i < 2048; ++i)
        REQUIRE (re[i] == Catch::Approx (original[i]).margin (1e-4));
}

TEST_CASE ("Fft concentrates a sine into one bin", "[fft]")
{
    syrup::Fft fft (2048);

    std::vector<float> re (2048), im (2048, 0.0f);
    for (std::size_t i = 0; i < 2048; ++i)
        re[i] = std::sin (2.0f * std::numbers::pi_v<float> * 16.0f * static_cast<float> (i) / 2048.0f);

    fft.transform (re, im, false);

    // Bin 16 must dominate; its neighbours must be small.
    float bin16 = std::hypot (re[16], im[16]);
    float bin15 = std::hypot (re[15], im[15]);
    float bin17 = std::hypot (re[17], im[17]);

    REQUIRE (bin16 > 100.0f * bin15);
    REQUIRE (bin16 > 100.0f * bin17);
}