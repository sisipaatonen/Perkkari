#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

namespace perkkari::dsp
{
// How much a sound keeps per sample when it falls by 60 dB in `seconds`.
inline float ringing(double seconds, double sampleRate)
{
    return static_cast<float>(std::exp(-std::numbers::ln10 * 3.0 / (seconds * sampleRate)));
}

// A bank of decaying sines. Each one turns a point around a circle that shrinks,
// so pitch and decay can change while it rings. Size is a multiple of 8, which lets
// the compiler work on many modes at once.
template <std::size_t Size>
class Modes
{
    static_assert(Size % 8 == 0);

public:
    using Values = std::array<float, Size>;

    void tune(std::size_t mode, double hertz, double sampleRate)
    {
        const auto angle = 2.0 * std::numbers::pi * hertz / sampleRate;
        cosine[mode] = static_cast<float>(std::cos(angle));
        sine[mode] = static_cast<float>(std::sin(angle));
    }

    void damp(std::size_t mode, float keep)
    {
        turnX[mode] = keep * cosine[mode];
        turnY[mode] = keep * sine[mode];
    }

    void push(std::size_t mode, float amount) { x[mode] += amount; }

    void push(const Values& gains, float amount)
    {
        for (std::size_t i = 0; i < Size; ++i)
            x[i] += gains[i] * amount;
    }

    void step()
    {
        for (std::size_t i = 0; i < Size; ++i)
        {
            const auto nextX = turnX[i] * x[i] - turnY[i] * y[i];
            y[i] = turnY[i] * x[i] + turnX[i] * y[i];
            x[i] = nextX;
        }
    }

    float sum() const
    {
        std::array<float, 8> lanes {};
        for (std::size_t i = 0; i < Size; i += 8)
            for (std::size_t lane = 0; lane < 8; ++lane)
                lanes[lane] += y[i + lane];
        return total(lanes);
    }

    float sum(const Values& gains) const
    {
        std::array<float, 8> lanes {};
        for (std::size_t i = 0; i < Size; i += 8)
            for (std::size_t lane = 0; lane < 8; ++lane)
                lanes[lane] += y[i + lane] * gains[i + lane];
        return total(lanes);
    }

    void clear()
    {
        x.fill(0.0f);
        y.fill(0.0f);
    }

private:
    static float total(const std::array<float, 8>& v)
    {
        return ((v[0] + v[4]) + (v[1] + v[5])) + ((v[2] + v[6]) + (v[3] + v[7]));
    }

    alignas(32) Values x {}, y {}, turnX {}, turnY {};
    Values cosine {}, sine {};
};
} // namespace perkkari::dsp
