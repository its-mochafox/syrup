#pragma once

#include "Wavetable.h"

#include <vector>

namespace syrup
{

// ---------------------------------------------------------------------------
// Factory wavetable content.
//
// All tables are built additively (band-limited by construction), normalised
// to +/-1 per frame and mip-mapped for anti-aliasing.
// ---------------------------------------------------------------------------

Wavetable makeSineTable (int frames = 1);
Wavetable makeShapeMorphTable (int frames = 64); // sine -> triangle -> saw -> square
Wavetable makePwmSweepTable (int frames = 64);   // pulse width sweep 5%..95%
Wavetable makeSawStackTable (int frames = 64);   // harmonic stack grows across frames
Wavetable makeFormantTable (int frames = 64);    // moving formant emphasis
Wavetable makeAnalogTable (int frames = 64);     // bright -> dark "analog" saw
Wavetable makeVowelTable (int frames = 64);      // vowel formant morph ah/eh/ee/oh/oo
Wavetable makePhaseTable (int frames = 64);      // phase-distortion morph

std::vector<Wavetable> createAllFactoryWavetables();
const char* getFactoryWavetableName (int index);
int getFactoryWavetableCount();

} // namespace syrup