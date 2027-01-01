#include "dsp/Drums.h"
#include <algorithm>
#include <cmath>

namespace perkkari::dsp
{
namespace
{
constexpr std::size_t kModes = 16;          // 12 of the skin and one of the air inside
constexpr std::size_t kAir = kModes - 1;
constexpr std::size_t kPositions = 64;
constexpr double kFirstZero = 2.404825557695773;    // of the Bessel function J0

using Gains = Modes<kModes>::Values;

// J_m(x) from its integral. The standard library of macOS has no Bessel functions.
double bessel(int m, double x)
{
    constexpr int steps = 64;
    auto sum = 0.0;
    for (int i = 0; i < steps; ++i)
    {
        const auto t = std::numbers::pi * (i + 0.5) / steps;
        sum += std::cos(m * t - x * std::sin(t));
    }
    return sum / steps;
}

// A hand touches the skin: one raised cosine with an area of 1.
class Touch
{
public:
    void start(double seconds, double sampleRate)
    {
        length = std::max(2.0, seconds * sampleRate);
        position = 0.0;
    }
    void clear() { position = length = 0.0; }
    bool active() const { return position < length; }
    float next()
    {
        position += 1.0;
        return position >= length ? 0.0f
                                  : static_cast<float>((1.0 - std::cos(2.0 * std::numbers::pi * position / length)) / length);
    }

private:
    double position = 0.0, length = 0.0;
};

// What a stroke needs on the audio thread, worked out beforehand.
struct Prepared
{
    Gains gains {}, keep {};
    BandPass band;
    float noiseKeep = 0.0f, noiseGain = 0.0f, level = 1.0f;
    double contact = 0.001;
    float airKeep = 0.0f;
};

class Skin
{
public:
    void prepare(double rate, double pitch, double airPitch, const std::vector<SkinMode>& shape)
    {
        sampleRate = rate;
        for (std::size_t i = 0; i < shape.size(); ++i)
            modes.tune(i, pitch * shape[i].ratio, rate);
        modes.tune(kAir, airPitch, rate);
        sleep.prepare(rate);
        clear();
    }

    void clear()
    {
        modes.clear();
        touch.clear();
        band.clear();
        burst = 0.0f;
        sleep.sleep();
    }

    // The new stroke also decides how the skin rings on: an open tone lets it ring, a hand
    // that stays damps everything that is still sounding.
    void strike(const Prepared& stroke, float force, std::uint64_t seed)
    {
        for (std::size_t i = 0; i < kAir; ++i)
            modes.damp(i, stroke.keep[i]);
        if (stroke.airKeep > 0.0f)
            modes.damp(kAir, stroke.airKeep);

        gains = stroke.gains;
        level = stroke.level * force;
        touch.start(stroke.contact * std::pow(std::max(force, 0.01f), -0.3f), sampleRate);

        const auto old = band;
        band = stroke.band;
        for (std::size_t i = 0; i < band.halves.size(); ++i)
        {
            band.halves[i].s1 = old.halves[i].s1;
            band.halves[i].s2 = old.halves[i].s2;
        }
        burst = stroke.noiseGain * level;
        burstKeep = stroke.noiseKeep;
        random = Random(seed);
        sleep.wake();
    }

    void render(float* left, float* right, int frames)
    {
        for (int i = 0; i < frames && ! sleep.asleep(); ++i)
        {
            if (touch.active())
                modes.push(gains, touch.next() * level);
            modes.step();
            auto out = modes.sum();
            if (burst > 1.0e-7f)
            {
                out += band.process(burst * random.noise());
                burst *= burstKeep;
            }
            left[i] += out;
            right[i] += out;
            sleep.hear(out);
            if (sleep.asleep())
                clear();
        }
    }

private:
    double sampleRate = 48000.0;
    Modes<kModes> modes;
    Gains gains {};
    Touch touch;
    BandPass band;
    Random random;
    Sleep sleep;
    float level = 0.0f, burst = 0.0f, burstKeep = 0.0f;
};

class Drums final : public Instrument
{
public:
    explicit Drums(const DrumRecipe& r) : recipe(r), skins(r.pitches.size()), ready(r.strokes.size()) {}

    void prepare(double sampleRate) override
    {
        for (std::size_t drum = 0; drum < skins.size(); ++drum)
        {
            auto air = 80.0;
            for (const auto& stroke : recipe.strokes)
                if (stroke.drum == static_cast<int>(drum) && stroke.airLevel > 0.0)
                    air = stroke.airPitch;
            skins[drum].prepare(sampleRate, recipe.pitches[drum], air, recipe.modes);
        }

        // How loud each mode is for a hit at 64 places between the centre and the rim.
        std::vector<Gains> places(kPositions);
        for (std::size_t p = 0; p < kPositions; ++p)
            for (std::size_t i = 0; i < recipe.modes.size(); ++i)
            {
                const auto& mode = recipe.modes[i];
                const auto zero = kFirstZero * mode.ratio;
                places[p][i] = static_cast<float>(std::abs(bessel(mode.diameters, zero * static_cast<double>(p) / (kPositions - 1))
                                                           / bessel(mode.diameters + 1, zero)));
            }

        for (std::size_t s = 0; s < ready.size(); ++s)
            prepareStroke(recipe.strokes[s], places, sampleRate, ready[s] = {});
    }

    void reset() override
    {
        for (auto& skin : skins)
            skin.clear();
    }

    bool start(const Stroke& stroke) override
    {
        for (std::size_t s = 0; s < ready.size(); ++s)
            if (recipe.strokes[s].letter == stroke.letter)
            {
                skins[static_cast<std::size_t>(recipe.strokes[s].drum)].strike(ready[s], stroke.force, stroke.seed);
                return true;
            }
        return false;
    }

    void render(float* left, float* right, int frames) override
    {
        for (auto& skin : skins)
            skin.render(left, right, frames);
    }

    // A hit is at its loudest at once.
    double lead(const Stroke&) const override { return 0.0; }

private:
    void prepareStroke(const DrumStroke& stroke, const std::vector<Gains>& places, double sampleRate, Prepared& result)
    {
        const auto drum = static_cast<std::size_t>(stroke.drum);
        const auto pitch = recipe.pitches[drum];

        // High modes die faster: 1 / T60 = s0 + s1 * f^2
        const auto slow = 1.0 / stroke.decayLow, fast = 1.0 / stroke.decayHigh;
        const auto s1 = (fast - slow) / (24.0 * pitch * pitch), s0 = slow - s1 * pitch * pitch;

        const auto place = std::clamp(stroke.position, 0.0, 1.0) * (kPositions - 1);
        const auto below = std::min(static_cast<std::size_t>(place), kPositions - 2);
        const auto share = static_cast<float>(place - static_cast<double>(below));
        for (std::size_t i = 0; i < recipe.modes.size(); ++i)
        {
            const auto hertz = pitch * recipe.modes[i].ratio;
            result.keep[i] = ringing(1.0 / (s0 + s1 * hertz * hertz), sampleRate);
            if (hertz < 0.45 * sampleRate)
                result.gains[i] = (places[below][i] + share * (places[below + 1][i] - places[below][i]))
                                  * static_cast<float>(std::pow(recipe.modes[i].ratio, -stroke.tilt));
        }
        result.gains[0] *= static_cast<float>(stroke.lowest);
        if (stroke.airLevel > 0.0)
        {
            result.gains[kAir] = static_cast<float>(stroke.airLevel);
            result.airKeep = ringing(stroke.airDecay, sampleRate);
        }
        result.contact = stroke.contact;
        result.band = makeBandPass(stroke.noiseLow, std::min(stroke.noiseHigh, 0.45 * sampleRate), sampleRate);
        result.noiseKeep = ringing(stroke.noiseDecay, sampleRate);

        // Set the noise against the skin, then the whole stroke against full level.
        if (stroke.noise > 0.0)
        {
            const auto skin = peak(drum, result, sampleRate);
            auto hissOnly = result;
            hissOnly.gains.fill(0.0f);
            hissOnly.noiseGain = 1.0f;
            result.noiseGain = static_cast<float>(stroke.noise) * skin / peak(drum, hissOnly, sampleRate);
        }
        result.level = kFullPeak / peak(drum, result, sampleRate);
    }

    // The loudest moment of a stroke on a drum at rest, on average over a few hits.
    float peak(std::size_t drum, const Prepared& stroke, double sampleRate)
    {
        constexpr int hits = 8;
        auto sum = 0.0f;
        std::vector<float> left(static_cast<std::size_t>(0.05 * sampleRate)), right(left.size());
        for (int hit = 0; hit < hits; ++hit)
        {
            std::fill(left.begin(), left.end(), 0.0f);
            skins[drum].clear();
            skins[drum].strike(stroke, 1.0f, hash(hit));
            skins[drum].render(left.data(), right.data(), static_cast<int>(left.size()));
            auto loudest = 0.0f;
            for (const auto sample : left)
                loudest = std::max(loudest, std::abs(sample));
            sum += loudest;
        }
        skins[drum].clear();
        return sum / hits;
    }

    const DrumRecipe recipe;
    std::vector<Skin> skins;
    std::vector<Prepared> ready;
};
} // namespace

std::unique_ptr<Instrument> makeDrums(const DrumRecipe& recipe)
{
    return std::make_unique<Drums>(recipe);
}
} // namespace perkkari::dsp
