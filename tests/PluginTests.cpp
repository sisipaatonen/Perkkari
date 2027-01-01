#include "plugin/Processor.h"
#include <catch2/catch_session.hpp>
#include <catch2/catch_test_macros.hpp>

namespace
{
using Layout = juce::AudioProcessor::BusesLayout;
const auto stereo = juce::AudioChannelSet::stereo();
const auto off = juce::AudioChannelSet::disabled();

Layout outputs(std::initializer_list<juce::AudioChannelSet> buses)
{
    Layout layout;
    for (const auto& bus : buses)
        layout.outputBuses.add(bus);
    return layout;
}
} // namespace

// Saved Logic projects depend on these. A failure here means that a code changed by mistake.
TEST_CASE("The plugin codes never change")
{
    CHECK(JucePlugin_PluginCode == 0x50726b6b);         // Prkk
    CHECK(JucePlugin_ManufacturerCode == 0x5065726b);   // Perk
    CHECK(JucePlugin_AUMainType == 0x61756d75);         // aumu, an instrument
}

TEST_CASE("One main output and four optional lane outputs")
{
    perkkari::Processor plugin;
    REQUIRE(plugin.getBusCount(true) == 0);
    REQUIRE(plugin.getBusCount(false) == 5);

    const juce::StringArray names { "Main", "Pulse", "Backbeat", "Hands", "Colour" };
    for (int i = 0; i < names.size(); ++i)
        CHECK(plugin.getBus(false, i)->getName() == names[i]);

    CHECK(plugin.getMainBusNumOutputChannels() == 2);
    CHECK(plugin.getTotalNumOutputChannels() == 2);

    CHECK(plugin.checkBusesLayoutSupported(outputs({ stereo, off, off, off, off })));
    CHECK(plugin.checkBusesLayoutSupported(outputs({ stereo, stereo, stereo, stereo, stereo })));
    CHECK(plugin.checkBusesLayoutSupported(outputs({ stereo, off, stereo, off, off })));
    CHECK_FALSE(plugin.checkBusesLayoutSupported(outputs({ off, stereo, stereo, stereo, stereo })));
    CHECK_FALSE(plugin.checkBusesLayoutSupported(outputs({ juce::AudioChannelSet::mono(), off, off, off, off })));
}

TEST_CASE("MIDI goes in, and nothing comes out late")
{
    perkkari::Processor plugin;
    CHECK(plugin.acceptsMidi());
    CHECK_FALSE(plugin.producesMidi());
    CHECK(plugin.getLatencySamples() == 0);
}

TEST_CASE("Every output is silent, whatever the host left in the buffer")
{
    perkkari::Processor plugin;
    REQUIRE(plugin.enableAllBuses());
    REQUIRE(plugin.getTotalNumOutputChannels() == 10);
    plugin.prepareToPlay(48000.0, 512);

    juce::AudioBuffer<float> audio(10, 512);
    for (int channel = 0; channel < 10; ++channel)
        juce::FloatVectorOperations::fill(audio.getWritePointer(channel), 0.5f, 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 63, 1.0f), 10);
    plugin.processBlock(audio, midi);
    CHECK(audio.getMagnitude(0, 512) <= 0.0f);
}

TEST_CASE("The saved state is versioned XML")
{
    perkkari::Processor plugin;
    juce::MemoryBlock state;
    plugin.getStateInformation(state);
    const auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), static_cast<int>(state.getSize()));
    REQUIRE(xml != nullptr);
    CHECK(xml->hasTagName("perkkari"));
    CHECK(xml->getIntAttribute("format") == 1);
}

TEST_CASE("The window opens at its planned size")
{
    perkkari::Processor plugin;
    const std::unique_ptr<juce::AudioProcessorEditor> editor(plugin.createEditorAndMakeActive());
    REQUIRE(editor != nullptr);
    CHECK(editor->getWidth() == 980);
    CHECK(editor->getHeight() == 680);

    // A picture of the window, for people.
    const auto folder = juce::SystemStats::getEnvironmentVariable("PERKKARI_PICTURES", {});
    if (folder.isNotEmpty())
    {
        const auto file = juce::File(folder).getChildFile("window.png");
        file.deleteFile();
        juce::FileOutputStream stream(file);
        juce::PNGImageFormat().writeImageToStream(editor->createComponentSnapshot(editor->getLocalBounds(), true, 2.0f), stream);
    }
}

int main(int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juceIsRunning;
    return Catch::Session().run(argc, argv);
}
