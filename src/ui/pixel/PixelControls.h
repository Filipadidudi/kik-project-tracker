#pragma once

#include "ui/pixel/PixelArt.h"

#include <functional>
#include <optional>

namespace ks
{

/** Chunky game button. Pressing it moves the face down onto its shadow. While its
    toggle state is on, it stays down and orange. */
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

    void setIcon (pixel::Icon newIcon) { icon = newIcon; repaint(); }

    /** Called when the button is dragged instead of clicked. */
    std::function<void()> onDrag;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;

private:
    std::optional<pixel::Icon> icon;
    Style style;
    int textSize;
    bool switchedOff = false, onCard = false, isDragged = false;
};

/** Slider with a square handle. */
class PixelSlider : public juce::Slider
{
public:
    /** onCard: for cream cards rather than the green frame. */
    explicit PixelSlider (bool isVertical = false, bool onCard = false);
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
    const bool onCard;
};

} // namespace ks
