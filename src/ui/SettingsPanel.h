#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/pixel/PixelControls.h"

#include <functional>

namespace ks
{

/** Settings page: MIDI notes, host tempo and version. */
class SettingsPanel final : public juce::Component
{
public:
    static constexpr int width = 424, height = 212;

    SettingsPanel();

    std::function<void()> onClose;
    std::function<void (int midiNote)> onAudition;

    /** Refreshes the tempo line when it changed. */
    void update (const LiveStatus&);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    static juce::Rectangle<int> getRow (std::size_t instrument);

private:
    int findRow (juce::Point<int>) const;

    juce::String tempo;
    int hoveredRow = -1;
    PixelButton close { {}, pixel::Icon::close, PixelButton::Style::green };
};

} // namespace ks
