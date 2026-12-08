#include "WavetableFactory.h"
#include "Fft.h"

#include <cmath>
#include <numbers>
#include <vector>

namespace syrup
{

namespace
{

constexpr int kHarmonics = 64;

/** Builds one frame from a harmonic spectrum using an inverse FFT.
    spectrum[k] holds the amplitude (0..1) of harmonic k+1; sine phase.
*/
std::vector<float> makeFrameFromSpectrum (const float spectrum[kHarmonics])
{
    const std::size_t n = static_cast<std::size_t> (Wavetable::frameSize);

    std::vector<float> re (n, 0.0f), im (n, 0.0f);

    for (int k = 0; k < kHarmonics; ++k)
    {
        const float amplitude = spectrum[k];
        if (amplitude <= 0.0f)
            continue;

        // Sine phase: X[k] = -i * a/2, mirrored at N-k.
        const std::size_t hk = static_cast<std::size_t> (k + 1);
        im[hk] -= amplitude * 0.5f;

        const std::size_t mirror = n - hk;
        im[mirror] += amplitude * 0.5f;
    }

    Fft fft (n);
    fft.transform (re, im, true);

    // Normalise to +/-1.
    float peak = 0.0f;
    for (float sample : re)
        peak = std::max (peak, std::abs (sample));

    if (peak > 0.0f)
        for (float& sample : re)
            sample /= peak;

    return re;
}

std::vector<Wavetable> buildTables (int frames)
{
    std::vector<Wavetable> tables;

    // --- Sine ---------------------------------------------------------------
    {
        std::vector<std::vector<float>> framesData;
        float spectrum[kHarmonics] = {};
        spectrum[0] = 1.0f;
        framesData.push_back (makeFrameFromSpectrum (spectrum));
        tables.push_back (Wavetable (std::move (framesData)));
    }

    // --- Shape morph: sine -> triangle -> saw -> square ---------------------
    {
        std::vector<std::vector<float>> framesData;

        for (int f = 0; f < frames; ++f)
        {
            const float t = frames == 1 ? 0.0f : static_cast<float> (f) / static_cast<float> (frames - 1);
            float spectrum[kHarmonics] = {};

            // Weight the four reference shapes across the morph.
            float wSine = 0, wTri = 0, wSaw = 0, wSquare = 0;
            const float seg = t * 3.0f;

            if (seg < 1.0f)
            {
                wSine = 1.0f - seg;
                wTri = seg;
            }
            else if (seg < 2.0f)
            {
                const float u = seg - 1.0f;
                wTri = 1.0f - u;
                wSaw = u;
            }
            else
            {
                const float u = seg - 2.0f;
                wSaw = 1.0f - u;
                wSquare = u;
            }

            for (int k = 0; k < kHarmonics; ++k)
            {
                const int h = k + 1;
                float aSine = h == 1 ? 1.0f : 0.0f;
                float aTri = (h % 2 == 1) ? ((h % 4 == 1) ? 1.0f : -1.0f) / (static_cast<float> (h) * h) : 0.0f;
                float aSaw = ((h % 2 == 1) ? 1.0f : -1.0f) / static_cast<float> (h);
                float aSquare = (h % 2 == 1) ? 1.0f / static_cast<float> (h) : 0.0f;

                spectrum[k] = wSine * aSine + wTri * aTri * 4.0f + wSaw * aSaw + wSquare * aSquare;
            }

            framesData.push_back (makeFrameFromSpectrum (spectrum));
        }

        tables.push_back (Wavetable (std::move (framesData)));
    }

    // --- PWM sweep ------------------------------------------------------------
    {
        std::vector<std::vector<float>> framesData;

        for (int f = 0; f < frames; ++f)
        {
            const float t = frames == 1 ? 0.5f : static_cast<float> (f) / static_cast<float> (frames - 1);
            const float duty = 0.05f + 0.90f * t;
            float spectrum[kHarmonics] = {};

            for (int k = 0; k < kHarmonics; ++k)
            {
                const float h = static_cast<float> (k + 1);
                spectrum[k] = std::sin (std::numbers::pi_v<float> * h * duty) / h;
            }

            framesData.push_back (makeFrameFromSpectrum (spectrum));
        }

        tables.push_back (Wavetable (std::move (framesData)));
    }

    // --- Saw stack: harmonic content grows across frames ----------------------
    {
        std::vector<std::vector<float>> framesData;

        for (int f = 0; f < frames; ++f)
        {
            const float t = frames == 1 ? 1.0f : static_cast<float> (f) / static_cast<float> (frames - 1);
            float spectrum[kHarmonics] = {};

            for (int k = 0; k < kHarmonics; ++k)
            {
                const float h = static_cast<float> (k + 1);
                const float ceiling = 2.0f + 62.0f * t; // harmonics kept
                spectrum[k] = (h <= ceiling ? 1.0f : 0.0f) / h;
            }

            framesData.push_back (makeFrameFromSpectrum (spectrum));
        }

        tables.push_back (Wavetable (std::move (framesData)));
    }

    // --- Formant: moving spectral emphasis ------------------------------------
    {
        std::vector<std::vector<float>> framesData;

        for (int f = 0; f < frames; ++f)
        {
            const float t = frames == 1 ? 0.0f : static_cast<float> (f) / static_cast<float> (frames - 1);
            const float center = 3.0f + 50.0f * t; // formant centre in harmonics
            float spectrum[kHarmonics] = {};

            for (int k = 0; k < kHarmonics; ++k)
            {
                const float h = static_cast<float> (k + 1);
                const float boost = std::exp (- (h - center) * (h - center) / 18.0f);
                spectrum[k] = (1.0f + 4.0f * boost) / h;
            }

            framesData.push_back (makeFrameFromSpectrum (spectrum));
        }

        tables.push_back (Wavetable (std::move (framesData)));
    }

    // --- Analog: bright -> dark saw --------------------------------------------
    {
        std::vector<std::vector<float>> framesData;

        for (int f = 0; f < frames; ++f)
        {
            const float t = frames == 1 ? 0.0f : static_cast<float> (f) / static_cast<float> (frames - 1);
            float spectrum[kHarmonics] = {};

            for (int k = 0; k < kHarmonics; ++k)
            {
                const float h = static_cast<float> (k + 1);
                const float rollOff = std::exp (-h / (4.0f + 40.0f * (1.0f - t)));
                spectrum[k] = rollOff / std::pow (h, 1.1f);
            }

            framesData.push_back (makeFrameFromSpectrum (spectrum));
        }

        tables.push_back (Wavetable (std::move (framesData)));
    }

    return tables;
}

} // namespace

Wavetable makeSineTable (int frames)
{
    std::vector<std::vector<float>> framesData;
    float spectrum[kHarmonics] = {};
    spectrum[0] = 1.0f;
    for (int f = 0; f < std::max (1, frames); ++f)
        framesData.push_back (makeFrameFromSpectrum (spectrum));

    Wavetable table (std::move (framesData));
    table.prepareMipmaps ();
    return table;
}

Wavetable makeShapeMorphTable (int frames)
{
    auto tables = buildTables (frames);
    auto& table = tables[1];
    table.prepareMipmaps ();
    return table;
}

Wavetable makePwmSweepTable (int frames)
{
    auto tables = buildTables (frames);
    auto& table = tables[2];
    table.prepareMipmaps ();
    return table;
}

Wavetable makeSawStackTable (int frames)
{
    auto tables = buildTables (frames);
    auto& table = tables[3];
    table.prepareMipmaps ();
    return table;
}

Wavetable makeFormantTable (int frames)
{
    auto tables = buildTables (frames);
    auto& table = tables[4];
    table.prepareMipmaps ();
    return table;
}

Wavetable makeAnalogTable (int frames)
{
    auto tables = buildTables (frames);
    auto& table = tables[5];
    table.prepareMipmaps ();
    return table;
}

std::vector<Wavetable> createAllFactoryWavetables()
{
    auto tables = buildTables (64);
    for (auto& table : tables)
        table.prepareMipmaps ();
    return tables;
}

const char* getFactoryWavetableName (int index)
{
    static const char* const names[] = { "Sine", "Shape Morph", "PWM Sweep", "Saw Stack", "Formant", "Analog" };
    const int count = getFactoryWavetableCount ();
    if (index < 0 || index >= count)
        return "Unknown";
    return names[index];
}

int getFactoryWavetableCount()
{
    return 6;
}

} // namespace syrup