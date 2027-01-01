#pragma once

#include <array>

namespace perkkari::dsp
{
// One resonance or one half of a band-pass: (1 - z^-2) * gain / (1 + a1 z^-1 + a2 z^-2)
struct Resonance
{
    float gain = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float s1 = 0.0f, s2 = 0.0f;

    float process(float in)
    {
        const auto out = gain * in + s1;
        s1 = s2 - a1 * out;
        s2 = -gain * in - a2 * out;
        return out;
    }
    void clear() { s1 = s2 = 0.0f; }
};

// Resonance at a frequency with a pole radius that is given for 44.1 kHz.
Resonance makeResonance(double hertz, double radiusAt44100, double gain, double sampleRate);

// Second-order Butterworth band-pass, as scipy.signal.butter(2, [low, high], "band").
struct BandPass
{
    std::array<Resonance, 2> halves;

    float process(float in) { return halves[1].process(halves[0].process(in)); }
    void clear()
    {
        for (auto& half : halves)
            half.clear();
    }
};
BandPass makeBandPass(double low, double high, double sampleRate);
} // namespace perkkari::dsp
