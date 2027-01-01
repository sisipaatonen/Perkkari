#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// The hardware look, shared with VOICER and Raiseri: a grey metal body, square keys,
// a dark display, and one accent colour for the main action and the playhead.
// Keys, knobs and display buttons come over from Raiseri's src/Look when a phase needs them.
namespace perkkari::ui
{
namespace colour
{
const juce::Colour body      { 0xffd3d7d9 };
const juce::Colour bodyLine  { 0xffb4babd };
const juce::Colour ink       { 0xff1b1f21 };
const juce::Colour inkSoft   { 0xff4a5154 };
const juce::Colour screen    { 0xff15191b };
const juce::Colour glow      { 0xffe9eded };
const juce::Colour glowSoft  { 0xff98a2a6 };
} // namespace colour

constexpr float corner = 9.0f;

juce::Font sans(float height, bool bold = false);
juce::Font mono(float height, bool bold = false);

void drawBody(juce::Graphics&, juce::Rectangle<int> bounds);
void drawScreen(juce::Graphics&, juce::Rectangle<float> bounds);
} // namespace perkkari::ui
