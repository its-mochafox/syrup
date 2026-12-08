#include <catch2/catch_test_macros.hpp>

#include "WavetableFactory.h"

#include <cmath>

TEST_CASE ("Factory wavetables are valid and normalised", "[factory]")
{
    const auto tables = syrup::createAllFactoryWavetables ();

    REQUIRE (tables.size () == static_cast<std::size_t> (syrup::getFactoryWavetableCount ()));

    for (std::size_t t = 0; t < tables.size (); ++t)
    {
        const auto& table = tables[t];

        REQUIRE (table.isValid ());
        REQUIRE (table.getNumFrames () > 0);
        REQUIRE (table.getNumMipLevels () > 1);

        for (const auto& frame : table.getFrames ())
        {
            double peak = 0.0;
            for (float s : frame)
            {
                REQUIRE (std::isfinite (s));
                peak = std::max (peak, static_cast<double> (std::abs (s)));
            }

            REQUIRE (peak > 0.5);  // something is there
            REQUIRE (peak <= 1.0 + 1e-4); // normalised
        }
    }
}

TEST_CASE ("Factory wavetable names are stable", "[factory]")
{
    REQUIRE (std::string (syrup::getFactoryWavetableName (0)) == "Sine");
    REQUIRE (std::string (syrup::getFactoryWavetableName (1)) == "Shape Morph");
    REQUIRE (std::string (syrup::getFactoryWavetableName (syrup::getFactoryWavetableCount () - 1)) == "Phase");
    REQUIRE (std::string (syrup::getFactoryWavetableName (999)) == "Unknown");

    // Every valid index resolves to a real name.
    for (int i = 0; i < syrup::getFactoryWavetableCount (); ++i)
        REQUIRE (std::string (syrup::getFactoryWavetableName (i)) != "Unknown");
}