#include "dsp/Modes.h"
#include "dsp/Random.h"
#include "dsp/Recipes.h"
#include <algorithm>
#include <atomic>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <new>
#include <vector>

using namespace perkkari::dsp;

// Counts every allocation, to catch one on the audio thread.
namespace
{
std::atomic<int> allocations { 0 };
}
void* operator new(std::size_t size)
{
    ++allocations;
    if (auto* memory = std::malloc(size))
        return memory;
    throw std::bad_alloc();
}
void operator delete(void* memory) noexcept { std::free(memory); }
void operator delete(void* memory, std::size_t) noexcept { std::free(memory); }

namespace
{
const std::string& recipes()
{
    static const auto text = []
    {
        std::ifstream file(PERKKARI_CONTENT "/recipes.json");
        return std::string { std::istreambuf_iterator<char>(file), {} };
    }();
    return text;
}

struct Sound
{
    std::vector<float> left, right;
};

// Plays the strokes one after the other, `gap` seconds apart, in blocks of a given size.
Sound play(Instrument& instrument, const std::vector<Stroke>& strokes, double rate, double gap, int block = 512, double tail = 0.6)
{
    const auto spacing = static_cast<std::size_t>(gap * rate);
    Sound sound;
    sound.left.resize(spacing * strokes.size() + static_cast<std::size_t>(tail * rate));
    sound.right.resize(sound.left.size());
    instrument.reset();
    for (std::size_t done = 0; done < sound.left.size();)
    {
        if (done % spacing == 0 && done / spacing < strokes.size())
            REQUIRE(instrument.start(strokes[done / spacing]));
        const auto next = done / spacing < strokes.size() ? (done / spacing + 1) * spacing : sound.left.size();
        const auto end = std::min({ sound.left.size(), next, done + static_cast<std::size_t>(block) });
        instrument.render(sound.left.data() + done, sound.right.data() + done, static_cast<int>(end - done));
        done = end;
    }
    return sound;
}

std::vector<Stroke> equalHits(char letter, int count)
{
    std::vector<Stroke> strokes;
    for (int i = 0; i < count; ++i)
        strokes.push_back({ .letter = letter, .force = 1.0f, .seed = hash(1, i) });
    return strokes;
}

float loudest(const std::vector<float>& samples)
{
    auto peak = 0.0f;
    for (const auto sample : samples)
        peak = std::max(peak, std::abs(sample));
    return peak;
}

struct Case
{
    const char* instrument;
    const char* letters;
};
const auto cases = { Case { "conga.pair", "OLSBMht" }, Case { "shaker.egg", "Fb" }, Case { "tamb.bright", "FbHXxR" } };
} // namespace

TEST_CASE("A mode keeps its pitch and its decay")
{
    const auto rate = GENERATE(44100.0, 48000.0, 96000.0, 192000.0);
    Modes<8> modes;
    modes.tune(0, 200.0, rate);
    modes.damp(0, ringing(0.5, rate));
    modes.push(0, 1.0f);

    auto crossings = 0;
    auto previous = 0.0f, late = 0.0f;
    const auto length = static_cast<int>(0.5 * rate);
    for (int i = 0; i < length; ++i)
    {
        modes.step();
        const auto now = modes.sum();
        crossings += previous < 0.0f && now >= 0.0f;
        previous = now;
        if (i > length - static_cast<int>(0.005 * rate))
            late = std::max(late, std::abs(now));
    }
    CHECK(std::abs(crossings - 100) <= 1);
    CHECK(std::abs(20.0f * std::log10(late) + 60.0f) < 1.0f);
}

TEST_CASE("Sixteen equal hits are sixteen different sounds")
{
    for (const auto& [id, letters] : cases)
    {
        const auto instrument = makeInstrument(recipes(), id);
        instrument->prepare(48000.0);
        const auto sound = play(*instrument, equalHits(letters[0], 16), 48000.0, 0.125);
        constexpr int size = 6000;
        for (int a = 0; a < 16; ++a)
            for (int b = a + 1; b < 16; ++b)
            {
                auto difference = 0.0, power = 0.0;
                for (int i = 0; i < size; ++i)
                {
                    const double x = sound.left[static_cast<std::size_t>(a * size + i)], y = sound.left[static_cast<std::size_t>(b * size + i)];
                    difference += (x - y) * (x - y);
                    power += x * x;
                }
                INFO(id << ", hits " << a + 1 << " and " << b + 1);
                CHECK(difference > 1.0e-4 * power);     // more than -40 dB apart
            }
    }
}

TEST_CASE("The block size changes nothing, and a take can be repeated")
{
    for (const auto& [id, letters] : cases)
    {
        const auto instrument = makeInstrument(recipes(), id);
        instrument->prepare(48000.0);
        std::vector<Stroke> strokes;
        for (const char* letter = letters; *letter != 0; ++letter)
            strokes.push_back({ .letter = *letter, .force = 0.7f, .seed = hash(5, *letter), .length = 0.2f });
        const auto expected = play(*instrument, strokes, 48000.0, 0.25, 512);
        for (const auto block : { 512, 32, 441, 4096 })
        {
            const auto again = play(*instrument, strokes, 48000.0, 0.25, block);
            INFO(id << ", blocks of " << block);
            CHECK(again.left == expected.left);
            CHECK(again.right == expected.right);
        }
    }
}

TEST_CASE("Every stroke works at every sample rate, and a full hit peaks near -12 dBFS")
{
    for (const auto& [id, letters] : cases)
        for (const auto rate : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        {
            const auto instrument = makeInstrument(recipes(), id);
            instrument->prepare(rate);
            for (const char* letter = letters; *letter != 0; ++letter)
            {
                auto sum = 0.0;
                for (std::uint64_t take = 0; take < 8; ++take)
                {
                    const auto sound = play(*instrument, { { .letter = *letter, .seed = hash(9, take), .length = 0.25f } }, rate, 0.5, 512, 0.1);
                    sum += 20.0 * std::log10(std::max(loudest(sound.left), loudest(sound.right)) + 1.0e-9f) / 8.0;
                }
                INFO(id << " " << *letter << " at " << rate << " Hz peaks at " << sum << " dBFS");
                CHECK(std::abs(sum + 12.0) < 2.0);
            }
        }
}

TEST_CASE("Playing never allocates memory")
{
    for (const auto& [id, letters] : cases)
    {
        const auto instrument = makeInstrument(recipes(), id);
        instrument->prepare(48000.0);
        std::vector<float> left(512), right(512);
        const auto before = allocations.load();
        auto understood = true;
        for (const char* letter = letters; *letter != 0; ++letter)
        {
            understood = instrument->start({ .letter = *letter, .seed = 3 }) && understood;
            for (int i = 0; i < 20; ++i)
                instrument->render(left.data(), right.data(), 512);
        }
        CHECK(allocations.load() == before);
        CHECK(understood);
    }
}

TEST_CASE("An instrument falls silent and wakes up again")
{
    for (const auto& [id, letters] : cases)
    {
        const auto instrument = makeInstrument(recipes(), id);
        instrument->prepare(48000.0);
        const auto sound = play(*instrument, equalHits(letters[0], 2), 48000.0, 3.0, 512, 0.5);
        CHECK(loudest({ sound.left.begin() + 2 * 48000, sound.left.begin() + 3 * 48000 }) <= 0.0f);
        CHECK(loudest({ sound.left.begin() + 3 * 48000, sound.left.end() }) > 0.1f);
    }
}

TEST_CASE("Unknown instruments and strokes are refused")
{
    CHECK_THROWS(makeInstrument(recipes(), "conga.trio"));
    CHECK_THROWS(makeInstrument("{", "conga.pair"));
    const auto instrument = makeInstrument(recipes(), "conga.pair");
    instrument->prepare(48000.0);
    CHECK_FALSE(instrument->start({ .letter = 'Z' }));
}
