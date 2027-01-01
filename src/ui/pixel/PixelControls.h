#pragma once

#include "ui/pixel/PixelArt.h"

#include <optional>

namespace ks
{

/** Chunky game button. Pressing it moves the face down onto its shadow. */
class PixelButton final : public juce::Button
{
public:
    enum class Style { cream, green, orange };

    PixelButton (const juce::String& label, std::optional<pixel::Icon>, Style, int textSize = 2);

    /** Switches off a button whose function does not exist yet. It stays
        clickable so that the interface can say when it will arrive. */
    void setSwitchedOff (bool);
    bool isSwitchedOff() const noexcept { return switchedOff; }

    /** Set when the button sits on a cream card rather than on the green frame. */
    void setOnCard (bool shouldBeOnCard) { onCard = shouldBeOnCard; }

    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;

private:
    std::optional<pixel::Icon> icon;
    Style style;
    int textSize;
    bool switchedOff = false, onCard = false;
};

/** Horizontal slider with a square handle. */
class PixelSlider final : public juce::Slider
{
public:
    PixelSlider();
    ~PixelSlider() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;

private:
    static constexpr int handleWidth = 7;

    /** Makes the handle stay under the mouse. */
    struct Metrics final : juce::LookAndFeel_V4
    {
        int getSliderThumbRadius (juce::Slider&) override { return handleWidth / 2; }
    };

    Metrics metrics;
};

} // namespace ks
