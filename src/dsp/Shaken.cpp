#include "dsp/Shaken.h"
#include "dsp/Filters.h"
#include "dsp/Modes.h"
#include "dsp/Random.h"
#include <algorithm>
#include <cmath>

namespace perkkari::dsp
{
namespace
{
constexpr std::size_t kMostModes = 72;      // 16 jingles with 4 modes, and the palm
constexpr std::size_t kPalm = kMostModes - 1;
constexpr float kRise = 0.35f;              // loudness of the swing just before the beads slam
constexpr double kSheenFrom = 6000.0;
constexpr double kPalmPitch = 180.0, kPalmDecay = 0.03;

class Shaken final : public Instrument
{
public:
    explicit Shaken(const ShakenRecipe& r) : recipe(r), perJingle(r.partials.size()) {}

    void prepare(double rate) override
    {
        sampleRate = rate;
        // PhISEM counts collisions per sample at 44.1 kHz.
        chance = static_cast<float>(recipe.beads / 1024.0 * 44100.0 / rate);
        grainKeep = static_cast<float>(std::exp(-1.0 / (recipe.grain * rate)));
        // New noise about 48,000 times a second, so that other sample rates sound alike.
        noiseHold = std::max(1, static_cast<int>(std::lround(rate / 48000.0)));
        sheenStep = static_cast<float>(1.0 - std::exp(-2.0 * std::numbers::pi * kSheenFrom / rate));
        sleep.prepare(rate);

        shell.clear();
        if (recipe.jingles == 0)
            for (const auto& p : recipe.partials)
                shell.push_back(makeResonance(p.pitch, p.radius, p.level, rate));
        else
            prepareJingles();

        calibrate();
    }

    void reset() override
    {
        for (auto& resonance : shell)
            resonance.clear();
        modes.clear();
        energy = grain = lowPart = held = palm = 0.0f;
        noiseAge = 0;
        swinging = rolling = false;
        for (auto& echo : echoes)
            echo = {};
        sleep.sleep();
    }

    bool start(const Stroke& stroke) override
    {
        const auto* kind = find(stroke.letter);
        if (kind == nullptr)
            return false;

        random = Random(stroke.seed);
        rolling = kind->rollRate > 0.0;
        if (rolling)
        {
            rollGap = static_cast<int>(sampleRate / kind->rollRate);
            rollCount = std::max(1, static_cast<int>(std::lround(stroke.length * kind->rollRate)));
            rollDone = 0;
            rollForce = stroke.force;
            rollMaxSwing = std::min(stroke.maxSwing, static_cast<float>(0.45 / kind->rollRate));
            untilNext = 0;
            current = kind;
        }
        else
            swing(*kind, stroke.force, stroke.maxSwing);
        sleep.wake();
        return true;
    }

    void render(float* left, float* right, int frames) override
    {
        for (int i = 0; i < frames && ! sleep.asleep(); ++i)
        {
            if (rolling)
                roll();
            const auto now = nextEnergy();
            const auto hit = now > 1.0e-5f && random.unit() < chance ? now * (0.4f + 0.6f * random.unit()) : 0.0f;
            auto l = 0.0f, r = 0.0f;
            if (recipe.jingles == 0)
                l = r = nextShell(hit);
            else
                nextJingles(hit, l, r);
            left[i] += l;
            right[i] += r;
            sleep.hear(std::max(std::abs(l), std::abs(r)));
            if (swinging || rolling)
                sleep.wake();
            else if (sleep.asleep())
                reset();
        }
    }

    double lead(const Stroke& stroke) const override
    {
        const auto* kind = find(stroke.letter);
        if (kind == nullptr)
            return 0.0;
        const auto room = kind->rollRate > 0.0 ? 0.45 / kind->rollRate : static_cast<double>(stroke.maxSwing);
        return std::min(kind->swing, room) + peakAfterSlam;
    }

private:
    const ShakenStroke* find(char letter) const
    {
        for (const auto& kind : recipe.strokes)
            if (kind.letter == letter)
                return &kind;
        return nullptr;
    }

    void prepareJingles()
    {
        modes = {};
        levels.fill(0.0f);
        panLeft.fill(0.0f);
        panRight.fill(0.0f);
        for (int jingle = 0; jingle < recipe.jingles; ++jingle)
        {
            // No two pairs are alike, but every pair stays the same for ever.
            Random own(hash(1, jingle));
            const auto stretch = 1.0 + 0.06 * own.noise();
            const auto place = 0.5 + 0.3 * own.noise();     // 0 is left, 1 is right
            for (std::size_t p = 0; p < perJingle; ++p)
            {
                const auto& partial = recipe.partials[p];
                const auto mode = static_cast<std::size_t>(jingle) * perJingle + p;
                const auto hertz = partial.pitch * stretch * (1.0 + 0.015 * own.noise());
                if (hertz > 0.45 * sampleRate)
                    continue;
                const auto keep = ringing(partial.decay, sampleRate);
                modes.tune(mode, hertz, sampleRate);
                modes.damp(mode, keep);
                // Scaled by the sine so that all sample rates and pitches get the same level.
                levels[mode] = static_cast<float>(partial.level * std::sqrt(1.0 - keep) / std::sin(2.0 * std::numbers::pi * hertz / sampleRate));
                panLeft[mode] = static_cast<float>(std::cos(0.5 * std::numbers::pi * place) * std::numbers::sqrt2);
                panRight[mode] = static_cast<float>(std::sin(0.5 * std::numbers::pi * place) * std::numbers::sqrt2);
            }
        }
        modes.tune(kPalm, kPalmPitch, sampleRate);
        modes.damp(kPalm, ringing(kPalmDecay, sampleRate));
        panLeft[kPalm] = panRight[kPalm] = 1.0f;
    }

    // Plays every stroke a few times to learn how loud it is and when it peaks.
    void calibrate()
    {
        level = 1.0f;
        palmLevel = 0.0f;
        peakAfterSlam = 0.0;
        reset();

        constexpr int hits = 12;
        const auto& main = recipe.strokes.front();
        const auto frames = static_cast<std::size_t>((main.swing + main.tail) * sampleRate);
        const auto window = static_cast<std::size_t>(0.002 * sampleRate);
        std::vector<float> left(frames), right(frames);
        auto loudness = 0.0f;
        auto moment = 0.0;
        for (int hit = 0; hit < hits; ++hit)
        {
            std::fill(left.begin(), left.end(), 0.0f);
            std::fill(right.begin(), right.end(), 0.0f);
            reset();
            start({ .letter = main.letter, .force = 1.0f, .seed = hash(2, hit) });
            render(left.data(), right.data(), static_cast<int>(frames));
            auto loudest = 0.0f, sum = 0.0f, most = 0.0f;
            std::size_t best = 0;
            for (std::size_t i = 0; i < frames; ++i)
            {
                loudest = std::max({ loudest, std::abs(left[i]), std::abs(right[i]) });
                sum += std::abs(left[i]) - (i >= window ? std::abs(left[i - window]) : 0.0f);
                if (sum > most)
                {
                    most = sum;
                    best = i;
                }
            }
            loudness += loudest / hits;
            moment += (static_cast<double>(best) - 0.5 * static_cast<double>(window)) / sampleRate / hits;
        }
        level = kFullPeak / loudness;
        peakAfterSlam = std::max(0.0, moment - main.swing);

        // One push makes the palm swing up to about 1, so this is its peak.
        palmLevel = loudness;
        reset();
    }

    void swing(const ShakenStroke& kind, float force, float room)
    {
        if (swinging)
            slam();
        swinging = true;
        swingLength = std::max(1, static_cast<int>(std::min(kind.swing, static_cast<double>(room)) * sampleRate));
        swingPosition = 0;
        swingForce = force;
        tailKeep = ringing(kind.tail, sampleRate);
        sheen = static_cast<float>(std::pow(10.0, kind.sheen / 20.0) - 1.0);
        thump = static_cast<float>(kind.thump) * force;
    }

    void slam()
    {
        swinging = false;
        energy = std::max(energy, swingForce);
        energyKeep = tailKeep;
        if (thump > 0.0f)
            palm = thump * palmLevel;
        thump = 0.0f;
    }

    float nextEnergy()
    {
        if (! swinging)
            return energy *= energyKeep;
        energy *= energyKeep;
        const auto rise = static_cast<float>(swingPosition) / static_cast<float>(swingLength);
        if (++swingPosition >= swingLength)
            slam();
        return std::max(energy, kRise * rise * rise * swingForce);
    }

    void roll()
    {
        if (untilNext-- > 0)
            return;
        if (rollDone == rollCount)
        {
            rolling = false;
            return;
        }
        const auto rise = rollCount > 1 ? 0.7f + 0.3f * static_cast<float>(rollDone) / static_cast<float>(rollCount - 1) : 1.0f;
        swing(*current, rollForce * rise, rollMaxSwing);
        ++rollDone;
        untilNext = rollGap - 1;
    }

    float nextShell(float hit)
    {
        grain = grain * grainKeep + hit;
        if (noiseAge++ % noiseHold == 0)
            held = random.noise();
        auto out = 0.0f;
        for (auto& resonance : shell)
            out += resonance.process(grain * held);
        lowPart += sheenStep * (out - lowPart);
        return (out + sheen * (out - lowPart)) * level;
    }

    void nextJingles(float hit, float& l, float& r)
    {
        // Each collision kicks one pair, and takes the kick back two samples later.
        // That leaves no rumble below the jingles.
        const auto& old = echoes[echoPosition];
        if (old.amount != 0.0f)
            kick(old.jingle, -old.amount);
        echoes[echoPosition] = {};
        if (hit > 0.0f)
        {
            echoes[echoPosition] = { random.below(recipe.jingles), hit * random.noise() };
            kick(echoes[echoPosition].jingle, echoes[echoPosition].amount);
        }
        echoPosition = (echoPosition + 1) % echoes.size();
        if (palm > 0.0f)
        {
            modes.push(kPalm, palm);
            palm = 0.0f;
        }
        modes.step();
        l = modes.sum(panLeft) * level;
        r = modes.sum(panRight) * level;
    }

    void kick(int jingle, float amount)
    {
        const auto first = static_cast<std::size_t>(jingle) * perJingle;
        for (auto mode = first; mode < first + perJingle; ++mode)
            modes.push(mode, levels[mode] * amount);
    }

    const ShakenRecipe recipe;
    const std::size_t perJingle;
    double sampleRate = 48000.0, peakAfterSlam = 0.0;
    float chance = 0.0f, level = 1.0f;
    Random random;
    Sleep sleep;

    // The swing
    bool swinging = false;
    int swingLength = 1, swingPosition = 0;
    float swingForce = 0.0f, tailKeep = 0.0f, energy = 0.0f, energyKeep = 0.0f;

    // The roll
    bool rolling = false;
    const ShakenStroke* current = nullptr;
    int rollGap = 1, rollCount = 0, rollDone = 0, untilNext = 0;
    float rollForce = 0.0f, rollMaxSwing = 1.0f;

    // Beads in a shell
    std::vector<Resonance> shell;
    float grain = 0.0f, grainKeep = 0.0f, held = 0.0f;
    int noiseHold = 1;
    unsigned noiseAge = 0;
    float sheen = 0.0f, sheenStep = 0.0f, lowPart = 0.0f;

    // Jingles in a ring
    struct Echo { int jingle = 0; float amount = 0.0f; };
    std::array<Echo, 2> echoes;
    std::size_t echoPosition = 0;
    Modes<kMostModes> modes;
    Modes<kMostModes>::Values levels {}, panLeft {}, panRight {};
    float palm = 0.0f, palmLevel = 0.0f, thump = 0.0f;
};
} // namespace

std::unique_ptr<Instrument> makeShaken(const ShakenRecipe& recipe)
{
    return std::make_unique<Shaken>(recipe);
}
} // namespace perkkari::dsp
