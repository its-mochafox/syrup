#include <catch2/catch_test_macros.hpp>

#include "Voice.h"
#include "WavetableFactory.h"

#include <cmath>
#include <vector>

namespace
{
syrup::VoiceSettings makeDefaultSettings (const syrup::Wavetable* table)
{
    syrup::VoiceSettings settings;
    settings.tableA = table;
    settings.tableB = nullptr;
    settings.levelA = 1.0f;
    settings.levelB = 0.0f;
    settings.filterEnabled = false;
    settings.ampLevel = 1.0f;
    return settings;
}

double renderPeak (syrup::Voice& voice, const syrup::VoiceSettings& settings, int samples)
{
    std::vector<float> l (static_cast<std::size_t> (samples), 0.0f);
    std::vector<float> r (static_cast<std::size_t> (samples), 0.0f);

    const float macros[4] = {};
    voice.render (l.data (), r.data (), samples, settings, {}, macros, 0, 0.5f, 0.0f, 0.0f, 0.0f, 1);

    double peak = 0.0;
    for (float s : l)
        peak = std::max (peak, static_cast<double> (std::abs (s)));
    for (float s : r)
        peak = std::max (peak, static_cast<double> (std::abs (s)));
    return peak;
}
} // namespace

TEST_CASE ("Voice produces sound on noteOn", "[voice]")
{
    auto table = syrup::makeSineTable (1);
    auto settings = makeDefaultSettings (&table);

    syrup::Voice voice;
    voice.prepare (48000.0);
    voice.noteOn (440.0f, 1.0f);

    const double peak = renderPeak (voice, settings, 4800);
    REQUIRE (peak > 0.1);
}

TEST_CASE ("Voice goes silent after release", "[voice]")
{
    auto table = syrup::makeSineTable (1);
    auto settings = makeDefaultSettings (&table);

    syrup::Voice voice;
    voice.prepare (48000.0);
    voice.noteOn (440.0f, 1.0f);
    renderPeak (voice, settings, 480);
    voice.noteOff ();

    // Render well past the release time (the amp envelope needs ~0.25 s to
    // decay), discarding the release tail, then verify silence.
    renderPeak (voice, settings, 24000);
    const double peak = renderPeak (voice, settings, 4800);
    REQUIRE (peak < 1e-3);
    REQUIRE (voice.isFinished ());
}

TEST_CASE ("Voice unison stacks voices", "[voice][unison]")
{
    auto table = syrup::makeSineTable (1);
    auto settings = makeDefaultSettings (&table);
    settings.unisonA.voiceCount = 8;
    settings.unisonA.detuneCents = 20.0f;
    settings.unisonA.spread = 1.0f;
    settings.unisonA.blend = 1.0f;

    syrup::Voice voice;
    voice.prepare (48000.0);
    voice.noteOn (440.0f, 1.0f);

    const double peak = renderPeak (voice, settings, 4800);
    REQUIRE (peak > 0.1);
    REQUIRE (std::isfinite (peak));
}

TEST_CASE ("Voice with mod matrix slot responds to macro", "[voice][mod]")
{
    auto table = syrup::makeSineTable (1);
    auto settings = makeDefaultSettings (&table);
    settings.levelA = 0.0f; // osc A level fully modulated

    syrup::ModSlot slot;
    slot.source = syrup::ModSource::Macro1;
    slot.destination = syrup::ModDestination::OscALevel;
    slot.amount = 1.0f;
    slot.enabled = true;

    syrup::Voice voice;
    voice.prepare (48000.0);
    voice.noteOn (440.0f, 1.0f);

    std::vector<float> l (4800, 0.0f), r (4800, 0.0f);
    const float macrosOn[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
    voice.render (l.data (), r.data (), 4800, settings, { slot }, macrosOn, 4, 0.5f, 0.0f, 0.0f, 0.0f, 2);

    double peak = 0.0;
    for (float s : l)
        peak = std::max (peak, static_cast<double> (std::abs (s)));

    REQUIRE (peak > 0.1);
}