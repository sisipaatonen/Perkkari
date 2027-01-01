#include "ui/Look.h"
#include "BinaryData.h"

namespace perkkari::ui
{
namespace
{
juce::Font font(const char* data, int size, float height)
{
    // Typefaces are cached by JUCE, so asking again is cheap.
    return juce::Font(juce::FontOptions(juce::Typeface::createSystemTypefaceFor(data, static_cast<size_t>(size)))
                          .withPointHeight(height));
}
} // namespace

juce::Font sans(float height, bool bold)
{
    return bold ? font(BinaryData::GeistBold_ttf, BinaryData::GeistBold_ttfSize, height)
                : font(BinaryData::GeistMedium_ttf, BinaryData::GeistMedium_ttfSize, height);
}

juce::Font mono(float height, bool bold)
{
    return bold ? font(BinaryData::GeistMonoSemiBold_ttf, BinaryData::GeistMonoSemiBold_ttfSize, height)
                : font(BinaryData::GeistMonoMedium_ttf, BinaryData::GeistMonoMedium_ttfSize, height);
}

void drawBody(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    g.fillAll(colour::body);
    g.setColour(juce::Colours::white.withAlpha(0.45f));
    g.fillRect(bounds.withHeight(1));
    g.setColour(colour::bodyLine);
    g.fillRect(bounds.withTop(bounds.getBottom() - 1));
}

void drawScreen(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.fillRoundedRectangle(bounds.translated(0.0f, 1.0f), corner);
    g.setColour(colour::screen);
    g.fillRoundedRectangle(bounds, corner);
}
} // namespace perkkari::ui
