#pragma once

#include <cstdint>

namespace perkkari::dsp
{
// Scrambles a number (SplitMix64).
constexpr std::uint64_t scramble(std::uint64_t x)
{
    x += 0x9e3779b97f4a7c15u;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9u;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebu;
    return x ^ (x >> 31);
}

// One seed from several numbers, such as take, lane, bar, step and stroke.
template <typename... Numbers>
constexpr std::uint64_t hash(Numbers... numbers)
{
    std::uint64_t seed = 0;
    ((seed = scramble(seed ^ static_cast<std::uint64_t>(numbers))), ...);
    return seed;
}

// The same seed always gives the same numbers.
class Random
{
public:
    explicit Random(std::uint64_t seed = 0) : state(scramble(seed) | 1u) {}

    float unit() { return static_cast<float>(next() >> 40) * 0x1p-24f; }    // 0 to 1
    float noise() { return 2.0f * unit() - 1.0f; }                          // -1 to 1
    int below(int limit) { return static_cast<int>(unit() * static_cast<float>(limit)); }

private:
    std::uint64_t next()
    {
        state ^= state >> 12;
        state ^= state << 25;
        state ^= state >> 27;
        return state * 0x2545f4914f6cdd1du;
    }
    std::uint64_t state;
};
} // namespace perkkari::dsp
