#pragma once

#include "ui/ChannelControls.h"

#include <array>
#include <functional>
#include <optional>

namespace ks
{

/** Groove page: 16 steps per bar for the 13 instruments. */
class GroovePanel final : public juce::Component
{
public:
    static constexpr int width = 612, height = 284;

    explicit GroovePanel (PluginProcessor&);

    std::function<void()> onClose;
    std::function<void (int midiNote)> onAudition;
    std::function<void (const juce::String&)> onMessage;

    /** Follows the playing step and changes made elsewhere. */
    void update();

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

    int getShownBar() const noexcept { return shownBar; }
    /** The instrument whose row is at this position. */
    std::optional<Instrument> getInstrumentAt (juce::Point<int>) const;
    /** step: 0 to 15 within the shown bar. */
    static juce::Rectangle<int> getCell (Instrument, int step);

private:
    struct Cell { Instrument instrument; int step; };
    std::optional<Cell> findCell (juce::Point<int>) const;
    void edit (const Pattern&);
    void replace (const Pattern&);
    void showBar (int);

    PluginProcessor& pluginProcessor;
    Pattern pattern, undoPattern;
    std::uint8_t paintedVelocity = 0;
    bool isPainting = false;
    int shownBar = 0, playingStep = -1;
    juce::String tempo;

    PixelButton close         { {}, pixel::Icon::close, PixelButton::Style::green };
    PixelButton previousPreset { {}, pixel::Icon::left, PixelButton::Style::green };
    PixelButton nextPreset    { {}, pixel::Icon::right, PixelButton::Style::green };
    std::array<std::unique_ptr<PixelButton>, Pattern::maxBars> barButtons;
    PixelButton addBar        { "+", std::nullopt, PixelButton::Style::cream, 1 };
    PixelButton removeBar     { "-", std::nullopt, PixelButton::Style::cream, 1 };
    PixelButton clear         { "Vider", std::nullopt, PixelButton::Style::cream, 1 };
    PixelButton undo          { "Annuler", std::nullopt, PixelButton::Style::cream, 1 };
};

} // namespace ks
