#include "dsp/Recipes.h"
#include "dsp/Drums.h"
#include "dsp/Shaken.h"
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace perkkari::dsp
{
namespace
{
using nlohmann::json;

char letterOf(const json& stroke)
{
    return stroke.at("letter").get<std::string>().at(0);
}

DrumRecipe readDrums(const json& instrument, const json& skin)
{
    DrumRecipe recipe;
    recipe.pitches = instrument.at("pitches").get<std::vector<double>>();
    for (const auto& mode : skin.at("modes"))
        recipe.modes.push_back({ mode.at(0), mode.at(1) });
    for (const auto& s : instrument.at("strokes"))
    {
        DrumStroke stroke;
        stroke.letter = letterOf(s);
        stroke.drum = s.at("drum");
        stroke.position = s.at("position");
        stroke.contact = s.at("contact").get<double>() * 0.001;
        stroke.decayLow = s.at("decay").at(0);
        stroke.decayHigh = s.at("decay").at(1);
        stroke.lowest = s.value("lowest", stroke.lowest);
        stroke.tilt = s.value("tilt", stroke.tilt);
        if (s.contains("noise"))
        {
            stroke.noise = s.at("noise");
            stroke.noiseLow = s.at("noiseBand").at(0);
            stroke.noiseHigh = s.at("noiseBand").at(1);
            stroke.noiseDecay = s.at("noiseDecay").get<double>() * 0.001;
        }
        if (s.contains("air"))
        {
            stroke.airPitch = s.at("air").at("pitch");
            stroke.airDecay = s.at("air").at("decay");
            stroke.airLevel = s.at("air").at("level");
        }
        if (stroke.drum < 0 || stroke.drum >= static_cast<int>(recipe.pitches.size()))
            throw std::runtime_error("a stroke names a drum that does not exist");
        recipe.strokes.push_back(stroke);
    }
    if (recipe.modes.size() > 15)
        throw std::runtime_error("a skin has at most 15 modes");
    return recipe;
}

ShakenRecipe readShaken(const json& instrument)
{
    if (instrument.contains("skin"))
        throw std::runtime_error("a tambourine with a skin is not built yet");

    ShakenRecipe recipe;
    recipe.beads = instrument.at("beads");
    recipe.grain = instrument.value("grain", 0.45) * 0.001;
    recipe.jingles = instrument.value("jingles", 0);
    if (recipe.jingles > 0)
        for (const auto& mode : instrument.at("modes"))
            recipe.partials.push_back({ .pitch = mode.at(0), .level = mode.at(2), .decay = mode.at(1) });
    else
        for (const auto& resonance : instrument.at("resonances"))
            recipe.partials.push_back({ .pitch = resonance.at(0), .level = resonance.at(2), .radius = resonance.at(1) });
    for (const auto& s : instrument.at("strokes"))
        recipe.strokes.push_back({ .letter = letterOf(s),
                                   .swing = s.at("swing").get<double>() * 0.001,
                                   .tail = s.at("tail").get<double>() * 0.001,
                                   .sheen = s.value("sheen", 0.0),
                                   .thump = s.value("thump", 0.0),
                                   .rollRate = s.value("rollRate", 0.0) });
    if (static_cast<std::size_t>(recipe.jingles) * recipe.partials.size() > 71 || recipe.strokes.empty())
        throw std::runtime_error("a tambourine has at most 71 jingle modes, and at least one stroke");
    return recipe;
}
} // namespace

std::unique_ptr<Instrument> makeInstrument(std::string_view recipes, const std::string& id)
{
    try
    {
        const auto all = json::parse(recipes);
        const auto& instrument = all.at("instruments").at(id);
        const auto model = instrument.at("model").get<std::string>();
        if (model == "drum")
            return makeDrums(readDrums(instrument, all.at("skin")));
        if (model == "shaken")
            return makeShaken(readShaken(instrument));
        throw std::runtime_error("the model \"" + model + "\" is not built yet");
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(id + ": " + error.what());
    }
}
} // namespace perkkari::dsp
