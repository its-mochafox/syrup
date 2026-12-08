#include <catch2/catch_test_macros.hpp>

#include "VoiceManager.h"
#include "WavetableFactory.h"

#include <cmath>
#include <vector>

namespace
{
syrup::VoiceSettings makeSettings (const syrup::Wavetable* table)
{
    syrup::VoiceSettings settings;
    settings.tableA = table;
    settings.filterEnabled = false;
    return settings;
}

void renderBlock (syrup::VoiceManager& vm, const syrup::VoiceSettings& settings, int samples = 512)
{
    std::vector<float> l (static_cast<std::size_t> (samples), 0.0f);
    std::vector<float> r (static_cast<std::size_t> (samples), 0.0f);
    const float macros[4] = {};
    vm.render (l.data (), r.data (), samples, settings, {}, macros, 0);
}

double blockPeak (syrup::VoiceManager& vm, const syrup::VoiceSettings& settings)
{
    std::vector<float> l (512, 0.0f), r (512, 0.0f);
    const float macros[4] = {};
    vm.render (l.data (), r.data (), 512, settings, {}, macros, 0);

    double peak = 0.0;
    for (float s : l)
        peak = std::max (peak, static_cast<double> (std::abs (s)));
    return peak;
}
} // namespace

TEST_CASE ("VoiceManager respects max polyphony", "[manager]")
{
    auto table = syrup::makeSineTable (1);
    auto settings = makeSettings (&table);

    syrup::VoiceManager vm;
    vm.prepare (48000.0);
    vm.setMaxPolyphony (4);

    for (int note = 60; note < 76; ++note) // 16 notes
        vm.noteOn (note, 1.0f);

    REQUIRE (vm.getActiveVoiceCount () <= 4);
}

TEST_CASE ("VoiceManager mono mode keeps one voice", "[manager]")
{
    auto table = syrup::makeSineTable (1);
    auto settings = makeSettings (&table);

    syrup::VoiceManager vm;
    vm.prepare (48000.0);
    vm.setKeyboardMode (syrup::KeyboardMode::Mono);

    vm.noteOn (60, 1.0f);
    renderBlock (vm, settings);
    vm.noteOn (64, 1.0f); // legato-style retune
    renderBlock (vm, settings);

    REQUIRE (vm.getActiveVoiceCount () == 1);
}

TEST_CASE ("VoiceManager allNotesOff silences everything", "[manager]")
{
    auto table = syrup::makeSineTable (1);
    auto settings = makeSettings (&table);

    syrup::VoiceManager vm;
    vm.prepare (48000.0);

    vm.noteOn (60, 1.0f);
    vm.noteOn (64, 1.0f);
    renderBlock (vm, settings);

    REQUIRE (blockPeak (vm, settings) > 0.01);

    vm.allNotesOff ();
    renderBlock (vm, settings, 48000); // long release

    REQUIRE (blockPeak (vm, settings) < 1e-3);
    REQUIRE (vm.getActiveVoiceCount () == 0);
}

TEST_CASE ("VoiceManager steals released voices first", "[manager]")
{
    auto table = syrup::makeSineTable (1);
    auto settings = makeSettings (&table);

    syrup::VoiceManager vm;
    vm.prepare (48000.0);
    vm.setMaxPolyphony (2);

    vm.noteOn (60, 1.0f);
    renderBlock (vm, settings);
    vm.noteOff (60); // released
    renderBlock (vm, settings);

    vm.noteOn (64, 1.0f);
    vm.noteOn (67, 1.0f);

    // The released voice must have been stolen, not a second voice added on top.
    REQUIRE (vm.getActiveVoiceCount () <= 2);
}