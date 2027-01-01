#include "ui/studio/StudioView.h"

#include "core/Instrument.h"
#include "ui/Theme.h"
#include "ui/pixel/PixelArt.h"

#include <algorithm>

namespace ks
{

namespace
{
    constexpr int scale = StudioAssets::scale;

    /** Three strokes fanning out above the impact, made of scene-sized pixels. */
    void drawImpact (juce::Graphics& g, juce::Point<int> centre, int length, bool bright)
    {
        constexpr int gap = 6, thickness = 3;
        const auto steps = length / scale;

        const auto drawStrokes = [&] (int margin)
        {
            for (int step = 0; step < steps; ++step)
            {
                const auto distance = gap + step;

                for (const auto& position : { juce::Point<int> (-distance, -distance * 2 / 3),
                                              juce::Point<int> (0, -distance - 1),
                                              juce::Point<int> (distance, -distance * 2 / 3) })
                    g.fillRect (juce::Rectangle<int> (thickness, thickness)
                                    .withCentre (position).expanded (margin) * scale + centre);
            }
        };

        // Dark outline, like every sprite: the drum heads are as light as the flash.
        g.setColour (juce::Colours::black);
        drawStrokes (1);
        g.setColour (juce::Colour (bright ? 0xfffff5b4 : 0xffeec37b));
        drawStrokes (0);
    }
}

StudioView::StudioView()
{
    setTitle ("Studio");
    setOpaque (false);
    canvas = juce::Image (juce::Image::ARGB, getScene().width * scale, getScene().height * scale, true);
    setRoom ({});
}

juce::String StudioView::setRoom (const juce::String& id)
{
    const auto& available = getScene().rooms;
    const auto match = std::find_if (available.begin(), available.end(), [&] (const auto& r) { return r.id == id; });
    const auto& chosen = match != available.end() ? *match : available.front();

    shownRoom = &chosen;
    room = assets->getRoom (chosen.id);
    needsRedraw = true;
    return chosen.id;
}

bool StudioView::updateFrame (double nowMs)
{
    auto frame = animator.getFrame (nowMs, scale);

    if (! needsRedraw && frame == shown)
        return false;

    shown = std::move (frame);
    needsRedraw = false;
    drawCanvas();
    repaint();
    return true;
}

void StudioView::drawCanvas()
{
    juce::Graphics g (canvas);
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    g.drawImageAt (room, 0, 0);

    for (std::size_t i = 0; i < shown.layers.size(); ++i)
    {
        const auto& layer = getScene().layers[i];
        const auto& state = shown.layers[i];

        if (state.isHeld)
            continue; // Already drawn in the drummer's hands.

        const auto image = layer.isAvatar ? assets->getPose (shown.pose)
                                          : assets->getSprite (state.showAlternate ? layer.alternate : layer.id);
        g.drawImageAt (image, layer.area.getX() * scale, layer.area.getY() * scale + state.offset);

        if (state.flashSize > 0)
            drawImpact (g, *layer.target * scale, state.flashSize, state.flashIsBright);
    }

    for (const auto& layer : getScene().layers)
        if (layer.isAvatar)
            g.drawImageAt (assets->getPoseFront (shown.pose), layer.area.getX() * scale, layer.area.getY() * scale);
}

juce::Rectangle<float> StudioView::getSceneBounds() const
{
    // Same scale on both axes: the scene is never stretched.
    return juce::RectanglePlacement (juce::RectanglePlacement::centred)
               .appliedTo (canvas.getBounds().toFloat(), getLocalBounds().toFloat());
}

void StudioView::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality); // Nearest neighbour: crisp pixels.
    g.drawImage (canvas, getSceneBounds());

    if (const auto note = hoveredNote >= 0 ? hoveredNote : selectedNote; note >= 0)
        drawLabel (g, note);
}

void StudioView::drawLabel (juce::Graphics& g, int note) const
{
    const auto target = targetForNote (note);
    const auto& layers = getScene().layers;
    const auto layer = std::find_if (layers.begin(), layers.end(), [note] (const auto& l)
    {
        return std::find (l.notes.begin(), l.notes.end(), note) != l.notes.end();
    });

    if (! target || layer == layers.end())
        return;

    const juce::String text (getInfo (target->instrument).label);
    const auto tip = sceneToLocal ({ layer->area.getCentreX(), layer->area.getY() - 2 });
    const auto box = juce::Rectangle<int> (pixel::getTextWidth (text, 1) + 14, 18)
                         .withCentre ({ tip.x, tip.y - 13 })
                         .constrainedWithin (getLocalBounds().reduced (2));

    pixel::fillNotched (g, box, theme::outline);
    g.fillRect (juce::Rectangle<int> (9, 4).withCentre ({ box.getCentreX(), box.getBottom() + 1 }));
    g.setColour (theme::cream);
    g.fillRect (box.reduced (2));
    g.fillRect (juce::Rectangle<int> (5, 3).withCentre ({ box.getCentreX(), box.getBottom() - 1 }));
    pixel::drawCentredText (g, text, box, 1, theme::outline);
}

void StudioView::setSelectedNote (int note)
{
    selectedNote = note;
    repaint();
}

juce::Point<int> StudioView::sceneToLocal (juce::Point<int> p) const
{
    const auto bounds = getSceneBounds();
    const auto factor = bounds.getWidth() / static_cast<float> (getScene().width);
    return (bounds.getPosition() + p.toFloat() * factor).roundToInt();
}

int StudioView::getNoteAt (juce::Point<int> position) const
{
    const auto bounds = getSceneBounds();

    if (bounds.isEmpty())
        return -1;

    const auto factor = static_cast<float> (canvas.getWidth()) / bounds.getWidth();
    const auto point = ((position.toFloat() - bounds.getPosition()) * factor).toInt();
    const auto& layers = getScene().layers;

    // Front to back, on the visible pixels only.
    for (auto layer = layers.rbegin(); layer != layers.rend(); ++layer)
    {
        if (layer->notes.empty())
            continue;

        const auto image = layer->isAvatar ? assets->getPose (getScene().idlePose) : assets->getSprite (layer->id);
        const auto local = point - layer->area.getPosition() * scale;

        if (image.getBounds().contains (local) && image.getPixelAt (local.x, local.y).getAlpha() > 0)
            return layer->notes.front();
    }

    // Small objects with gaps, such as the tambourine: accept a close miss.
    constexpr int tolerance = 12 * scale;

    for (const auto& layer : layers)
        if (layer.target && (*layer.target * scale).getDistanceFrom (point) <= tolerance)
            return layer.notes.front();

    return -1;
}

void StudioView::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isLeftButtonDown())
        return;

    if (const auto note = getNoteAt (e.getPosition()); note < 0)
    {
        if (onBackgroundClick) onBackgroundClick();
    }
    else if (onHit)
    {
        onHit (note);
    }
}

void StudioView::mouseMove (const juce::MouseEvent& e)
{
    const auto note = getNoteAt (e.getPosition());

    setHoveredNote (note);
    setMouseCursor (note >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void StudioView::mouseExit (const juce::MouseEvent&)
{
    setHoveredNote (-1);
}

void StudioView::setHoveredNote (int note)
{
    if (note == hoveredNote)
        return;

    hoveredNote = note;
    repaint();
}

} // namespace ks
