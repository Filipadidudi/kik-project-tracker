#pragma once

#include "ui/studio/StudioAnimator.h"
#include "ui/studio/StudioAssets.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace ks
{

/** The animated studio. Click an instrument to play and select it; its name only
    shows while the mouse is over it or while it is selected. */
class StudioView final : public juce::Component
{
public:
    StudioView();

    std::function<void (int midiNote)> onHit;
    std::function<void()> onBackgroundClick;

    const SceneManifest& getScene() const noexcept { return assets->getScene(); }

    /** Unknown ids select the first room. Returns the id actually shown. */
    juce::String setRoom (const juce::String& id);
    const SceneManifest::Room& getRoom() const noexcept { return *shownRoom; }

    /** Keeps the name of an instrument visible; -1 for none. */
    void setSelectedNote (int note);
    /** Shows a name as if the mouse were over it: used while a file is dragged. */
    void setHoveredNote (int note);

    void hit (int note, float velocity, double nowMs) { animator.hit (note, velocity, nowMs); }

    /** Redraws the scene if something changed. Returns true if it did. */
    bool updateFrame (double nowMs);

    /** Note played by a click at this position, or -1. */
    int getNoteAt (juce::Point<int> position) const;

    /** Where a point of the scene appears in this component. */
    juce::Point<int> sceneToLocal (juce::Point<int> scenePoint) const;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> getSceneBounds() const;
    void drawCanvas();
    void drawLabel (juce::Graphics&, int note) const;

    juce::SharedResourcePointer<StudioAssets> assets;
    StudioAnimator animator { assets->getScene() };
    const SceneManifest::Room* shownRoom = nullptr;
    juce::Image room, canvas;
    int hoveredNote = -1, selectedNote = -1;
    StudioAnimator::Frame shown;
    bool needsRedraw = true;
};

} // namespace ks
