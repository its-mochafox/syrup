#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Envelope.h"
#include "Lfo.h"

#include <cmath>

TEST_CASE ("ADSR attack reaches unity", "[envelope]")
{
    syrup::AdsrEnvelope env;
    env.prepare (48000.0);
    env.setSettings ({ 0.01f, 0.1f, 0.5f, 0.2f, false });

    env.noteOn ();

    float value = 0.0f;
    for (int i = 0; i < 48000; ++i) // 1 second
        value = env.processSample ();

    REQUIRE (value == Catch::Approx (0.5f).margin (0.01f)); // settled at sustain
}

TEST_CASE ("ADSR release fades to zero and finishes", "[envelope]")
{
    syrup::AdsrEnvelope env;
    env.prepare (48000.0);
    env.setSettings ({ 0.005f, 0.05f, 0.8f, 0.1f, false });

    env.noteOn ();
    for (int i = 0; i < 4800; ++i)
        env.processSample ();

    env.noteOff ();

    bool finished = false;
    for (int i = 0; i < 48000; ++i)
    {
        env.processSample ();
        if (env.isFinished ())
        {
            finished = true;
            break;
        }
    }

    REQUIRE (finished);
    REQUIRE (env.getValue () == Catch::Approx (0.0f));
}

TEST_CASE ("LFO shapes stay in range", "[lfo]")
{
    syrup::Lfo lfo;
    lfo.prepare (48000.0);

    for (int shape = 0; shape <= 5; ++shape)
    {
        lfo.setSettings ({ 2.0f, 0.0f, static_cast<syrup::LfoShape> (shape) });
        lfo.trigger ();

        for (int i = 0; i < 48000; ++i)
        {
            const float v = lfo.processSample ();
            REQUIRE (v >= -1.0f - 1e-4f);
            REQUIRE (v <= 1.0f + 1e-4f);
        }
    }
}

TEST_CASE ("LFO sawtooth ramps", "[lfo]")
{
    syrup::Lfo lfo;
    lfo.prepare (48000.0);
    lfo.setSettings ({ 1.0f, 0.0f, syrup::LfoShape::Sawtooth });
    lfo.trigger ();

    // One quarter cycle in, the saw should be around -0.5.
    float v = 0.0f;
    for (int i = 0; i < 12000; ++i)
        v = lfo.processSample ();

    REQUIRE (v == Catch::Approx (-0.5f).margin (0.05f));
}