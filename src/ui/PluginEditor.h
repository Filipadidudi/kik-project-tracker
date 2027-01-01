#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/PadComponent.h"
#include "ui/studio/StudioView.h"

#include <array>
#include <memory>

namespace ks
{

/** Animated studio, pads, master level and a diagnostic line. */
class PluginEditor final : public juce::AudioProcessorEditor
{
public:
    explicit PluginEditor (PluginProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Collects what the audio thread reported and animates the scene. */
    void updateFrame (double nowSeconds);

    static constexpr int minWidth = 640, minHeight = 520, maxWidth = 2000, maxHeight = 1400;

private:
    juce::String describeStatus() const;

    PluginProcessor& pluginProcessor;
    std::array<std::unique_ptr<PadComponent>, numInstruments> pads;

    StudioView studio;
    juce::Label title, subtitle, statusLine, masterLabel;
    juce::ComboBox roomSelector;
    juce::Slider masterSlider { juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight };
    juce::AudioProcessorValueTreeState::SliderAttachment masterAttachment;

    double lastFrameTime = 0.0;
    juce::VBlankAttachment vblank;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

} // namespace ks
