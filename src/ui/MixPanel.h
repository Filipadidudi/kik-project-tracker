#pragma once

#include "ui/ChannelControls.h"

#include <array>
#include <functional>
#include <memory>

namespace ks
{

/** Mix page: volume, mute and solo of the 13 instruments. */
class MixPanel final : public juce::Component
{
public:
    static constexpr int width = 612, height = 236;

    explicit MixPanel (PluginProcessor&);

    std::function<void()> onClose;
    std::function<void (int midiNote)> onAudition;
    std::function<void (const juce::String&)> onMessage;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    struct Strip
    {
        ChannelSlider volume { ParamIDs::Channel::volume, true };
        ChannelToggle mute { ParamIDs::Channel::mute, "M" };
        ChannelToggle solo { ParamIDs::Channel::solo, "S" };
    };

    static juce::Rectangle<int> getStripArea (std::size_t);

    std::array<std::unique_ptr<Strip>, numInstruments> strips;
    PixelButton close { {}, pixel::Icon::close, PixelButton::Style::green };
};

} // namespace ks
