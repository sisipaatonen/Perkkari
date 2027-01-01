#include "plugin/Processor.h"
#include "ui/Editor.h"

namespace perkkari
{
namespace
{
// Goes up when the saved state changes. Later versions open every earlier number.
constexpr int kStateFormat = 1;
} // namespace

Processor::Processor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Main", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Pulse", juce::AudioChannelSet::stereo(), false)
                         .withOutput("Backbeat", juce::AudioChannelSet::stereo(), false)
                         .withOutput("Hands", juce::AudioChannelSet::stereo(), false)
                         .withOutput("Colour", juce::AudioChannelSet::stereo(), false))
{
}

bool Processor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    if (! layout.inputBuses.isEmpty() || layout.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    for (const auto& lane : layout.outputBuses)
        if (! lane.isDisabled() && lane != juce::AudioChannelSet::stereo())
            return false;
    return true;
}

void Processor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&)
{
    audio.clear();
}

juce::AudioProcessorEditor* Processor::createEditor()
{
    return new ui::Editor(*this);
}

void Processor::getStateInformation(juce::MemoryBlock& data)
{
    juce::XmlElement state("perkkari");
    state.setAttribute("format", kStateFormat);
    copyXmlToBinary(state, data);
}

void Processor::setStateInformation(const void*, int)
{
    // Format 1 holds no settings yet.
}
} // namespace perkkari

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new perkkari::Processor();
}
