#include "ui/PadComponent.h"

#include "ui/Theme.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

namespace ks
{

PadComponent::PadComponent (Instrument i)
    : instrument (i),
      // Ableton Live calls note 60 "C3".
      noteName (juce::MidiMessage::getMidiNoteName (getInfo (i).mainNote, true, true, 3))
{
    setName (getInfo (i).label);
    setTitle (getInfo (i).label);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PadComponent::flash (float velocity)
{
    brightness = juce::jmax (brightness, 0.25f + 0.75f * velocity);
    repaint();
}

void PadComponent::advance (double elapsedSeconds)
{
    if (brightness <= 0.0f)
        return;

    brightness *= static_cast<float> (std::exp (-elapsedSeconds / 0.09));

    if (brightness < 0.01f)
        brightness = 0.0f;

    repaint();
}

void PadComponent::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds();
    const auto lit = brightness > 0.5f;

    g.setColour (theme::panel.interpolatedWith (theme::accent, brightness));
    g.fillRect (area);
    g.setColour (isMouseOver() ? theme::accent : theme::outline);
    g.drawRect (area, 2);

    const auto height = static_cast<float> (area.getHeight());
    auto content = area.reduced (8);

    g.setColour (lit ? theme::background : theme::textDim);
    g.setFont (juce::FontOptions (juce::jlimit (11.0f, 18.0f, height * 0.15f)));
    g.drawText (noteName, content.removeFromBottom (content.getHeight() / 3), juce::Justification::centred);

    g.setColour (lit ? theme::background : theme::text);
    g.setFont (juce::FontOptions (juce::jlimit (13.0f, 26.0f, height * 0.2f), juce::Font::bold));
    g.drawFittedText (getName(), content, juce::Justification::centredBottom, 1);
}

void PadComponent::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isLeftButtonDown() && onHit)
        onHit (instrument);
}

} // namespace ks
