#include "dsp/Filters.h"
#include <cmath>
#include <complex>
#include <numbers>

namespace perkkari::dsp
{
namespace
{
constexpr auto pi = std::numbers::pi;
}

Resonance makeResonance(double hertz, double radiusAt44100, double gain, double sampleRate)
{
    const auto radius = std::pow(radiusAt44100, 44100.0 / sampleRate);
    Resonance r;
    r.gain = static_cast<float>(gain * (1.0 - radius));
    r.a1 = static_cast<float>(-2.0 * radius * std::cos(2.0 * pi * hertz / sampleRate));
    r.a2 = static_cast<float>(radius * radius);
    return r;
}

BandPass makeBandPass(double low, double high, double sampleRate)
{
    using Complex = std::complex<double>;
    const auto warp = [&] (double hertz) { return 2.0 * sampleRate * std::tan(pi * hertz / sampleRate); };
    const auto from = warp(low), to = warp(high);
    const auto width = to - from, centre = std::sqrt(from * to);
    const auto middle = std::polar(1.0, 2.0 * std::atan(centre / (2.0 * sampleRate)));

    // The low-pass pole splits into two band-pass poles. Each makes one half with its mirror image.
    const auto pole = 0.5 * width * std::polar(1.0, 0.75 * pi);
    const auto split = std::sqrt(pole * pole - centre * centre);
    BandPass result;
    for (std::size_t i = 0; i < 2; ++i)
    {
        const auto analog = i == 0 ? pole + split : pole - split;
        const auto digital = (2.0 * sampleRate + analog) / (2.0 * sampleRate - analog);
        const auto a1 = -2.0 * digital.real(), a2 = std::norm(digital);
        const auto back = 1.0 / middle;
        const Complex response = (1.0 - back * back) / (1.0 + a1 * back + a2 * back * back);
        result.halves[i].gain = static_cast<float>(1.0 / std::abs(response));
        result.halves[i].a1 = static_cast<float>(a1);
        result.halves[i].a2 = static_cast<float>(a2);
    }
    return result;
}
} // namespace perkkari::dsp
