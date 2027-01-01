#include "ui/Editor.h"
#include "ui/Look.h"

namespace perkkari::ui
{
namespace
{
constexpr int kWidth = 980, kHeight = 680;
constexpr int kMargin = 20;
constexpr int kTop = 50;
} // namespace

Editor::Editor(juce::AudioProcessor& owner) : AudioProcessorEditor(owner)
{
    setTitle("Perkkari");
    setSize(kWidth, kHeight);
}

void Editor::paint(juce::Graphics& g)
{
    drawBody(g, getLocalBounds());
    g.setColour(colour::ink);
    g.setFont(sans(21.0f, true));
    g.drawText("PERKKARI", kMargin, 13, 160, 26, juce::Justification::centredLeft);
    g.setColour(colour::inkSoft);
    g.setFont(sans(12.5f));
    g.drawText(PERKKARI_VERSION, kWidth - kMargin - 120, 13, 120, 26, juce::Justification::centredRight);

    const auto screen = getLocalBounds().reduced(kMargin).withTop(kTop);
    drawScreen(g, screen.toFloat());
    auto text = screen.reduced(18, 13).removeFromBottom(40);
    g.setColour(colour::glow);
    g.setFont(mono(16.0f, true));
    g.drawText("No sound yet", text.removeFromTop(20), juce::Justification::centredLeft);
    g.setColour(colour::glowSoft.brighter(0.2f));
    g.setFont(sans(13.0f));
    g.drawText("This version only checks that Logic opens Perkkari, as stereo and as multi-output.", text, juce::Justification::centredLeft);
}
} // namespace perkkari::ui
