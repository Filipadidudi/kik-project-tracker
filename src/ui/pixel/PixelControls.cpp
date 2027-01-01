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

void PixelButton::mouseDown (const juce::MouseEvent& e)
{
    isDragged = false;
    juce::Button::mouseDown (e);
}

void PixelButton::mouseDrag (const juce::MouseEvent& e)
{
    if (onDrag == nullptr)
    {
        juce::Button::mouseDrag (e);
    }
    else if (! isDragged && e.getDistanceFromDragStart() > 5)
    {
        isDragged = true;
        setState (juce::Button::buttonNormal); // The system swallows the end of the drag.
        onDrag();
    }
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
        const auto staysDown = getToggleState();
        isDown = isDown || staysDown;

        switch (staysDown ? Style::orange : style)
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

PixelSlider::PixelSlider (bool isVertical, bool isOnCard)
    : juce::Slider (isVertical ? juce::Slider::LinearVertical : juce::Slider::LinearHorizontal, juce::Slider::NoTextBox), onCard (isOnCard)
{
    setLookAndFeel (&metrics);
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setScrollWheelEnabled (false); // Scrolling over a fader must not change the mix.
}

void PixelSlider::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds();
    const auto proportion = valueToProportionOfLength (getValue());
    const auto thickness = onCard ? 6 : 9;
    const auto filled = onCard ? theme::green : theme::orangeLight;
    const auto empty = onCard ? theme::creamShade : theme::green;
    juce::Rectangle<int> track, handle, filledPart;

    if (isVertical())
    {
        track = area.withSizeKeepingCentre (thickness, area.getHeight());
        handle = area.withSizeKeepingCentre (17, handleWidth).withY (juce::roundToInt ((1.0 - proportion) * (area.getHeight() - handleWidth)));
        filledPart = track.withTop (handle.getCentreY());
    }
    else
    {
        track = area.withSizeKeepingCentre (area.getWidth(), thickness);
        handle = area.withSizeKeepingCentre (handleWidth, onCard ? 13 : 17).withX (juce::roundToInt (proportion * (area.getWidth() - handleWidth)));
        filledPart = track.withRight (handle.getCentreX());
    }

    if (! onCard)
    {
        g.setColour (theme::outline);
        g.fillRect (track);
        track = track.reduced (isVertical() ? 2 : 1, isVertical() ? 1 : 2);
    }

    g.setColour (empty);
    g.fillRect (track);
    g.setColour (filled);
    g.fillRect (filledPart.getIntersection (track));

    if (onCard)
    {
        g.setColour (theme::outline);
        g.fillRect (handle);
        handle = handle.reduced (1);
    }

    g.setColour (onCard ? theme::orange : theme::cream);
    g.fillRect (handle);
}

} // namespace ks
