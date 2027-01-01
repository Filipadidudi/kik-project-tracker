#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Text and icons drawn pixel by pixel on the logical grid. */
namespace ks::pixel
{

enum class Icon { play, stop, left, right, dice, groove, search, mixer, midi, gear, speaker, close, swap, lock, plus };

/** Width of a text in the 5 x 7 font, at 1, 2 or 3 logical pixels per dot.
    Everything is shown in capitals; French accents are supported. */
int getTextWidth (const juce::String&, int size);
constexpr int getTextHeight (int size) { return 7 * size; }

/** Draws with the top-left of the capitals at the given position. */
void drawText (juce::Graphics&, const juce::String&, juce::Point<int> position, int size, juce::Colour);

/** Centred in the area. */
void drawCentredText (juce::Graphics&, const juce::String&, juce::Rectangle<int> area, int size, juce::Colour);

/** The text, shortened with "..." if needed. */
juce::String shortenToFit (const juce::String&, int size, int maxWidth);

juce::Point<int> getIconSize (Icon);
void drawIcon (juce::Graphics&, Icon, juce::Point<int> position, juce::Colour);

/** A rectangle whose corner pixels are missing. */
void fillNotched (juce::Graphics&, juce::Rectangle<int>, juce::Colour);

} // namespace ks::pixel
