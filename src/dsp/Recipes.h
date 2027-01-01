#pragma once

#include "dsp/Instrument.h"
#include <memory>
#include <string>
#include <string_view>

namespace perkkari::dsp
{
// Builds one instrument, such as "conga.pair", from the text of content/recipes.json.
// Throws std::runtime_error when the text is broken or the instrument cannot be built yet.
std::unique_ptr<Instrument> makeInstrument(std::string_view recipes, const std::string& id);
} // namespace perkkari::dsp
