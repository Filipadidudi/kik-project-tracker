#include "ui/MixPanel.h"

#include "ui/Theme.h"

namespace ks
{

MixPanel::MixPanel (PluginProcessor& processor)
{
    setTitle ("Mix");
    close.setTitle ("Fermer");
    close.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (close);

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        strips[i] = std::make_unique<Strip>();
        auto& strip = *strips[i];
        strip.volume.connect (processor, instrumentAt (i));
        strip.volume.onMessage = [this] (const juce::String& text) { if (onMessage) onMessage (text); };
        strip.mute.connect (processor, instrumentAt (i));
        strip.solo.connect (processor, instrumentAt (i));

        for (auto* child : std::initializer_list<juce::Component*> { &strip.volume, &strip.mute, &strip.solo })
            addAndMakeVisible (child);
    }
}

juce::Rectangle<int> MixPanel::getStripArea (std::size_t i)
{
    return { 10 + static_cast<int> (i) * 45, 36, 44, height - 46 };
}

void MixPanel::paint (juce::Graphics& g)
{
    // Ten characters do not fit in a strip.
    static constexpr std::array<const char*, numInstruments> shortNames { "Kick", "Snare", "Clap", "Hat", "Open", "Rim", "Tom",
                                                                          "Crash", "Ride", "Shaker", "Tamb", "Perc", "FX" };
    paintSheet (g, getLocalBounds(), getTitle());

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto area = getStripArea (i);

        if (i % 2 == 0)
            pixel::fillNotched (g, area, theme::cream.interpolatedWith (theme::creamShade, 0.25f));

        pixel::drawCentredText (g, shortNames[i], area.withHeight (16), 1, theme::outline);
    }
}

void MixPanel::resized()
{
    close.setBounds (width - 34, 5, 25, 25);

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        auto area = getStripArea (i).reduced (1, 3);
        auto buttons = area.removeFromBottom (22);
        strips[i]->mute.setBounds (buttons.removeFromLeft (21));
        strips[i]->solo.setBounds (buttons);
        strips[i]->volume.setBounds (area.withTrimmedTop (16).withTrimmedBottom (6));
    }
}

void MixPanel::mouseDown (const juce::MouseEvent& e)
{
    for (std::size_t i = 0; i < numInstruments; ++i)
        if (getStripArea (i).withHeight (16).contains (e.getPosition()) && onAudition)
            onAudition (getInfo (instrumentAt (i)).mainNote);
}

} // namespace ks
