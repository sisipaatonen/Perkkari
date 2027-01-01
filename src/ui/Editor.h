#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace perkkari::ui
{
class Editor final : public juce::AudioProcessorEditor
{
public:
    explicit Editor(juce::AudioProcessor&);
    void paint(juce::Graphics&) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Editor)
};
} // namespace perkkari::ui
