#pragma once

#include <cstdint>

namespace perkkari::dsp
{
struct Stroke
{
    char letter = 0;            // as in content/patterns.txt
    float force = 1.0f;         // 1 is a level 9 hit
    std::uint64_t seed = 0;     // where all randomness of this stroke comes from
    float length = 0.125f;      // seconds, for rolls
    float maxSwing = 1.0f;      // seconds that a shaken instrument has to swing
};

// A level 9 hit peaks here, -12 dBFS.
constexpr float kFullPeak = 0.251189f;

// One instrument that stays alive for the whole song, so a new hit lands on a drum
// that may still be ringing.
class Instrument
{
public:
    virtual ~Instrument() = default;

    // Measures every stroke and sets its level. Takes a while, so never on the audio thread.
    virtual void prepare(double sampleRate) = 0;

    // Forgets everything that still rings.
    virtual void reset() = 0;

    // Starts a stroke now. Returns false if the instrument cannot play it.
    virtual bool start(const Stroke&) = 0;

    // Adds the sound to both channels.
    virtual void render(float* left, float* right, int frames) = 0;

    // Seconds from the start of a stroke to its loudest moment.
    virtual double lead(const Stroke&) const = 0;
};

// Skips an instrument that has stayed below -100 dBFS for 200 ms.
class Sleep
{
public:
    void prepare(double sampleRate) { limit = static_cast<int>(0.2 * sampleRate); }
    void wake() { quiet = 0; }
    bool asleep() const { return quiet >= limit; }
    void hear(float sample) { quiet = sample > 1.0e-5f || sample < -1.0e-5f ? 0 : quiet + 1; }
    void sleep() { quiet = limit; }

private:
    int limit = 0, quiet = 0;
};
} // namespace perkkari::dsp
