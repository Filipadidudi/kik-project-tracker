#pragma once

#include "ui/studio/StudioAnimator.h"
#include "ui/studio/StudioAssets.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace ks
{

/** The animated studio. Click an instrument to play it. */
class StudioView final : public juce::Component
{
public:
    StudioView();

    std::function<void (int midiNote)> onHit;

    const SceneManifest& getScene() const noexcept { return assets->getScene(); }

    /** Unknown ids select the first room. Returns the id actually shown. */
    juce::String setRoom (const juce::String& id);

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

private:
    juce::Rectangle<float> getSceneBounds() const;
    void drawCanvas();

    juce::SharedResourcePointer<StudioAssets> assets;
    StudioAnimator animator { assets->getScene() };
    juce::Image room, canvas;
    StudioAnimator::Frame shown;
    bool needsRedraw = true;
};

} // namespace ks
