// Renders strokes of one instrument to a WAV file.
//
//   perkkari-render <recipes.json> <instrument> <out.wav> [--rate 48000] [--seed 1] [--block 512] < strokes
//
// Each line of input is one stroke: the second where it peaks, its letter, its force from
// 0 to 1, and for a roll its length in seconds. Prints how long before the first line the
// file starts, because shaken sounds begin early.
#include "dsp/Random.h"
#include "dsp/Recipes.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <vector>

namespace
{
using perkkari::dsp::Stroke;

struct Event
{
    double time = 0.0;
    Stroke stroke;
};

std::vector<Event> readEvents(std::istream& in, std::uint64_t seed)
{
    std::vector<Event> events;
    for (std::string line; std::getline(in, line);)
    {
        std::istringstream words(line);
        Event event;
        if (! (words >> event.time >> event.stroke.letter >> event.stroke.force))
            continue;
        words >> event.stroke.length;
        event.stroke.seed = perkkari::dsp::hash(seed, events.size());
        // A hand swings for at most 45% of the time since the last stroke.
        if (! events.empty())
            event.stroke.maxSwing = static_cast<float>(0.45 * std::max(0.01, event.time - events.back().time));
        events.push_back(event);
    }
    return events;
}

// 16 bit, and mono when both channels are the same.
void writeWav(const std::string& path, const std::vector<float>& left, const std::vector<float>& right, int rate)
{
    const auto channels = left == right ? 1 : 2;
    std::string data;
    const auto put = [&data] (std::uint32_t value, int bytes)
    {
        for (int i = 0; i < bytes; ++i)
            data.push_back(static_cast<char>(value >> (8 * i) & 0xff));
    };
    const auto size = static_cast<std::uint32_t>(left.size()) * static_cast<std::uint32_t>(channels) * 2;
    data += "RIFF";
    put(36 + size, 4);
    data += "WAVEfmt ";
    put(16, 4);
    put(1, 2);
    put(static_cast<std::uint32_t>(channels), 2);
    put(static_cast<std::uint32_t>(rate), 4);
    put(static_cast<std::uint32_t>(rate * channels * 2), 4);
    put(static_cast<std::uint32_t>(channels * 2), 2);
    put(16, 2);
    data += "data";
    put(size, 4);
    for (std::size_t i = 0; i < left.size(); ++i)
        for (int channel = 0; channel < channels; ++channel)
        {
            const auto sample = std::clamp(channel == 0 ? left[i] : right[i], -1.0f, 1.0f);
            put(static_cast<std::uint32_t>(std::lround(sample * 32767.0f)), 2);
        }
    std::ofstream(path, std::ios::binary).write(data.data(), static_cast<std::streamsize>(data.size()));
}
} // namespace

int main(int argc, char* argv[])
{
    if (argc < 4)
    {
        std::cerr << "usage: perkkari-render <recipes.json> <instrument> <out.wav> [--rate N] [--seed N] [--block N] < strokes\n";
        return 2;
    }
    auto rate = 48000, block = 512;
    std::uint64_t seed = 1;
    for (int i = 4; i + 1 < argc; i += 2)
    {
        const std::string name = argv[i];
        const auto value = std::stoll(argv[i + 1]);
        if (name == "--rate")
            rate = static_cast<int>(value);
        else if (name == "--seed")
            seed = static_cast<std::uint64_t>(value);
        else if (name == "--block")
            block = static_cast<int>(value);
    }

    try
    {
        std::ifstream file(argv[1]);
        const std::string recipes { std::istreambuf_iterator<char>(file), {} };
        const auto instrument = perkkari::dsp::makeInstrument(recipes, argv[2]);
        instrument->prepare(rate);

        auto events = readEvents(std::cin, seed);
        if (events.empty())
            throw std::runtime_error("no strokes to play");
        auto early = 0.0, last = 0.0;
        for (auto& event : events)
        {
            event.time -= instrument->lead(event.stroke);
            early = std::max(early, -event.time);
            last = std::max(last, event.time + event.stroke.length);
        }
        std::stable_sort(events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.time < b.time; });

        std::vector<float> left(static_cast<std::size_t>((early + last + 0.8) * rate)), right(left.size());
        std::size_t done = 0, next = 0;
        while (done < left.size())
        {
            auto end = std::min(left.size(), done + static_cast<std::size_t>(block));
            while (next < events.size())
            {
                const auto start = static_cast<std::size_t>(std::lround((events[next].time + early) * rate));
                if (start > done)
                {
                    end = std::min(end, start);
                    break;
                }
                if (! instrument->start(events[next].stroke))
                    throw std::runtime_error(std::string("cannot play the stroke ") + events[next].stroke.letter);
                ++next;
            }
            instrument->render(left.data() + done, right.data() + done, static_cast<int>(end - done));
            done = end;
        }
        writeWav(argv[3], left, right, rate);
        std::cout << early << std::endl;
    }
    catch (const std::exception& error)
    {
        std::cerr << "error: " << error.what() << std::endl;
        return 1;
    }
}
