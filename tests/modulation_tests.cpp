#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Modulation.h"

#include <vector>

TEST_CASE ("ModEngine applies static slot amounts per block", "[mod]")
{
    syrup::ModEngine engine;

    syrup::ModSlot slot;
    slot.source = syrup::ModSource::Macro1;
    slot.destination = syrup::ModDestination::OscAWtPosition;
    slot.amount = 0.25f;
    slot.curve = 0.0f;
    slot.enabled = true;
    engine.setSlots ({ slot });

    syrup::ModBlockContext ctx;
    const float macros[4] = { 0.5f, 0.0f, 0.0f, 0.0f };
    ctx.macros = macros;
    ctx.numMacros = 4;

    engine.prepareBlock (ctx);

    REQUIRE (engine.applyTo (syrup::ModDestination::OscAWtPosition, 0.5f, ctx)
             == Catch::Approx (0.625f));
}

TEST_CASE ("ModEngine respects bipolar amounts and disabled slots", "[mod]")
{
    syrup::ModEngine engine;

    syrup::ModSlot positive;
    positive.source = syrup::ModSource::Macro2;
    positive.destination = syrup::ModDestination::FilterCutoff;
    positive.amount = -0.5f;
    engine.setSlots ({ positive });

    syrup::ModBlockContext ctx;
    const float macros[4] = { 0.0f, 1.0f, 0.0f, 0.0f };
    ctx.macros = macros;
    ctx.numMacros = 4;

    engine.prepareBlock (ctx);

    REQUIRE (engine.getModSum (syrup::ModDestination::FilterCutoff, ctx) == Catch::Approx (-0.5f));

    positive.enabled = false;
    engine.setSlots ({ positive });
    engine.prepareBlock (ctx);

    REQUIRE (engine.getModSum (syrup::ModDestination::FilterCutoff, ctx) == Catch::Approx (0.0f));
}

TEST_CASE ("ModEngine curves shape the response", "[mod]")
{
    syrup::ModEngine engine;

    syrup::ModSlot slot;
    slot.source = syrup::ModSource::Macro3;
    slot.destination = syrup::ModDestination::AmpLevel;
    slot.amount = 1.0f;
    engine.setSlots ({ slot });

    auto evalAt = [] (float curve, float sourceValue)
    {
        syrup::ModEngine e;
        syrup::ModSlot s;
        s.source = syrup::ModSource::Macro3;
        s.destination = syrup::ModDestination::AmpLevel;
        s.amount = 1.0f;
        s.curve = curve;
        e.setSlots ({ s });

        syrup::ModBlockContext ctx;
        const float macros[4] = { 0.0f, 0.0f, sourceValue, 0.0f };
        ctx.macros = macros;
        ctx.numMacros = 4;
        e.prepareBlock (ctx);

        return e.getModSum (syrup::ModDestination::AmpLevel, ctx);
    };

    // Linear curve passes the value through.
    REQUIRE (evalAt (0.0f, 0.5f) == Catch::Approx (0.5f));
    // Positive curves suppress low values (exponential response).
    REQUIRE (evalAt (1.0f, 0.25f) < 0.25f);
    // Negative curves push towards a step.
    REQUIRE (evalAt (-1.0f, 0.25f) > 0.25f);
}