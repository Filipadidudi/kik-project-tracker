#include "ui/ChannelControls.h"

#include "ui/Theme.h"

namespace ks
{

ChannelSlider::ChannelSlider (ParamIDs::Channel c, bool isVertical) : PixelSlider (isVertical, true), channel (c) {}

void ChannelSlider::connect (PluginProcessor& processor, Instrument instrument)
{
    onValueChange = nullptr;
    attachment.reset();

    auto& parameters = processor.getParameters();
    const auto id = ParamIDs::forChannel (instrument, channel);
    auto* parameter = parameters.getParameter (id);
    setTitle (parameter->getName (64));
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (parameters, id, *this);

    onValueChange = [this, parameter]
    {
        if (isMouseButtonDown() && onMessage)
            onMessage (parameter->getName (64) + " " + parameter->getCurrentValueAsText() + " " + parameter->getLabel());
    };
}

ChannelToggle::ChannelToggle (ParamIDs::Channel c, const juce::String& label)
    : channel (c), button (label, std::nullopt, PixelButton::Style::cream, 1)
{
    button.setClickingTogglesState (true);
    addAndMakeVisible (button);
}

void ChannelToggle::connect (PluginProcessor& processor, Instrument instrument)
{
    attachment.reset();
    const auto id = ParamIDs::forChannel (instrument, channel);
    button.setTitle (processor.getParameters().getParameter (id)->getName (64));
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.getParameters(), id, button);
}

juce::Rectangle<int> paintSheet (juce::Graphics& g, juce::Rectangle<int> bounds, const juce::String& title)
{
    const auto sheet = bounds.withTrimmedRight (4).withTrimmedBottom (4);
    pixel::fillNotched (g, sheet.translated (4, 4), theme::outline);
    pixel::fillNotched (g, sheet, theme::outline);
    g.setColour (theme::cream);
    g.fillRect (sheet.reduced (2));
    g.setColour (theme::background);
    g.fillRect (sheet.reduced (3).withHeight (28));
    pixel::drawText (g, title, { 10, 10 }, 2, theme::cream);
    return sheet;
}

} // namespace ks
