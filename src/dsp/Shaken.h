#pragma once

#include "dsp/Instrument.h"
#include <memory>
#include <vector>

namespace perkkari::dsp
{
struct ShakenStroke
{
    char letter = 0;
    double swing = 0.045;       // seconds until the beads slam into the wall
    double tail = 0.09;         // seconds to fall by 60 dB after that
    double sheen = 0.0;         // dB more above 6 kHz
    double thump = 0.0;         // peak of the palm, relative to the jingles
    double rollRate = 0.0;      // strokes per second, for a roll
};

struct Partial
{
    double pitch = 0.0, level = 1.0;
    double radius = 0.0;        // of a shell resonance, at 44.1 kHz
    double decay = 0.0;         // seconds, of a jingle
};

struct ShakenRecipe
{
    double beads = 60.0;
    double grain = 0.00045;     // seconds in which one collision fades to a third
    int jingles = 0;            // pairs of jingles. None means beads in a shell.
    std::vector<Partial> partials;
    std::vector<ShakenStroke> strokes;
};

// Shakers and tambourines. Beads collide at random moments, as in Perry Cook's PhISEM.
std::unique_ptr<Instrument> makeShaken(const ShakenRecipe&);
} // namespace perkkari::dsp
