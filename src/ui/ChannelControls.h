#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/pixel/PixelControls.h"

#include <functional>
#include <memory>

namespace ks
{

/** Slider on a parameter of an instrument. Announces its value while dragged. */
class ChannelSlider final : public PixelSlider
{
public:
    ChannelSlider (ParamIDs::Channel, bool isVertical);

    void connect (PluginProcessor&, Instrument);
    std::function<void (const juce::String&)> onMessage;

private:
    const ParamIDs::Channel channel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

/** Mute, solo or separate output of an instrument. */
class ChannelToggle final : public juce::Component
{
public:
    ChannelToggle (ParamIDs::Channel, const juce::String& label);

    void connect (PluginProcessor&, Instrument);
    void resized() override { button.setBounds (getLocalBounds()); }

private:
    const ParamIDs::Channel channel;
    PixelButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

/** Frame shared by the card and the pages: shadow, outline, cream sheet and green
    title bar. Returns the sheet without its shadow. */
juce::Rectangle<int> paintSheet (juce::Graphics&, juce::Rectangle<int> bounds, const juce::String& title);

} // namespace ks
