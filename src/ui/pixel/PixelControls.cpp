#include "ui/pixel/PixelControls.h"

#include "ui/Theme.h"

namespace ks
{

namespace
{
    constexpr int shadowDepth = 3;
}

PixelButton::PixelButton (const juce::String& label, std::optional<pixel::Icon> i, Style s, int size)
    : juce::Button (label), icon (i), style (s), textSize (size)
{
    setButtonText (label);
    setWantsKeyboardFocus (false); // The space bar belongs to the DAW.
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PixelButton::setSwitchedOff (bool off)
{
    switchedOff = off;
    setMouseCursor (off ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
    repaint();
}

void PixelButton::paintButton (juce::Graphics& g, bool isHighlighted, bool isDown)
{
    auto area = getLocalBounds();
    juce::Colour face, light, shade, ink;

    if (switchedOff)
    {
        // Flat and dim: reads as "not plugged in".
        const auto backdrop = onCard ? theme::cream : theme::background;
        face = backdrop.interpolatedWith (onCard ? theme::creamShade : theme::green, 0.3f);
        ink = backdrop.interpolatedWith (onCard ? theme::creamShade : theme::greenLight, onCard ? 1.0f : 0.6f);
        light = shade = face;
        pixel::fillNotched (g, area.withTrimmedBottom (shadowDepth), onCard ? theme::creamShade : theme::outline);
        area = area.withTrimmedBottom (shadowDepth).reduced (2);
    }
    else
    {
        switch (style)
        {
            case Style::cream:  face = theme::cream;  light = juce::Colours::white; shade = theme::creamShade;  ink = theme::outline; break;
            case Style::green:  face = theme::green;  light = theme::greenLight;    shade = theme::background;  ink = theme::cream;   break;
            case Style::orange: face = theme::orange; light = theme::orangeLight;   shade = theme::orangeShade; ink = theme::outline; break;
        }

        if (isHighlighted)
            face = face.interpolatedWith (light, 0.35f);

        if (isDown)
            area.removeFromTop (shadowDepth);

        pixel::fillNotched (g, area, theme::outline);
        area = area.reduced (2);

        if (! isDown)
            area.removeFromBottom (shadowDepth);
    }

    g.setColour (face);
    g.fillRect (area);
    g.setColour (light);
    g.fillRect (area.withHeight (1));
    g.fillRect (area.withWidth (1));
    g.setColour (shade);
    g.fillRect (area.withTop (area.getBottom() - (isDown ? 1 : 3)));

    const auto centre = area.withTrimmedBottom (2);
    const auto label = getButtonText();
    const auto textWidth = pixel::getTextWidth (label, textSize);
    const auto iconSize = icon ? pixel::getIconSize (*icon) : juce::Point<int>();
    const auto gap = icon && label.isNotEmpty() ? (textSize > 1 ? 5 : 6) : 0;
    auto x = centre.getX() + (centre.getWidth() - iconSize.x - gap - textWidth) / 2;

    if (icon)
        pixel::drawIcon (g, *icon, { x, centre.getY() + (centre.getHeight() - iconSize.y) / 2 }, ink);

    pixel::drawText (g, label, { x + iconSize.x + gap, centre.getY() + (centre.getHeight() - pixel::getTextHeight (textSize)) / 2 }, textSize, ink);
}

PixelSlider::PixelSlider() : juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox)
{
    setLookAndFeel (&metrics);
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PixelSlider::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds();
    const auto track = area.withSizeKeepingCentre (area.getWidth(), 9);
    const auto inside = track.reduced (1, 2);
    const auto proportion = valueToProportionOfLength (getValue());
    const auto handleX = area.getX() + juce::roundToInt (proportion * (area.getWidth() - handleWidth));

    g.setColour (theme::outline);
    g.fillRect (track);
    g.setColour (theme::green);
    g.fillRect (inside);
    g.setColour (theme::orangeLight);
    g.fillRect (inside.withRight (juce::jmax (inside.getX(), handleX)));
    g.setColour (theme::cream);
    g.fillRect (handleX, area.getCentreY() - 8, handleWidth, 17);
}

} // namespace ks
