#pragma once

#include "dsp/Filters.h"
#include "dsp/Instrument.h"
#include "dsp/Modes.h"
#include "dsp/Random.h"
#include <memory>
#include <vector>

namespace perkkari::dsp
{
struct SkinMode
{
    int diameters = 0;      // m, how many straight lines stay still
    double ratio = 1.0;     // pitch above the lowest mode
};

struct DrumStroke
{
    char letter = 0;
    int drum = 0;
    double position = 0.8;          // 0 is the centre, 1 the rim
    double contact = 0.001;         // seconds that the hand touches the skin
    double decayLow = 0.4;          // seconds, for the lowest mode ...
    double decayHigh = 0.1;         // ... and for a mode five times higher
    double lowest = 1.0;            // level of the lowest mode
    double tilt = 0.5;              // how fast higher modes get weaker
    double noise = 0.0;             // peak of the hand noise, relative to the skin
    double noiseLow = 1500.0, noiseHigh = 6000.0, noiseDecay = 0.01;
    double airPitch = 0.0, airDecay = 0.3, airLevel = 0.0;
};

struct DrumRecipe
{
    std::vector<double> pitches;    // one for each drum
    std::vector<SkinMode> modes;
    std::vector<DrumStroke> strokes;
};

// Congas, bongos and other drums with a skin.
std::unique_ptr<Instrument> makeDrums(const DrumRecipe&);
} // namespace perkkari::dsp
