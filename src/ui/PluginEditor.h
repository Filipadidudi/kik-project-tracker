#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/PadComponent.h"

#include <array>
#include <memory>

namespace ks
{

/** Phase 0 test interface: pads, master level and a diagnostic line. */
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Collects what the audio thread reported and animates the pads. */
    void updateFrame (double elapsedSeconds);

private:
    juce::String describeStatus() const;

    PluginProcessor& pluginProcessor;
    std::array<std::unique_ptr<PadComponent>, numInstruments> pads;

    juce::Label title, subtitle, statusLine, masterLabel;
    juce::Slider masterSlider { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::AudioProcessorValueTreeState::SliderAttachment masterAttachment;

    double lastFrameTime = 0.0;
    juce::VBlankAttachment vblank;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

} // namespace ks
