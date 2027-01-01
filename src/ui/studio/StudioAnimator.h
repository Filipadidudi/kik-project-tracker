#pragma once

#include "ui/studio/SceneManifest.h"

namespace ks
{

/** Turns played notes into what the scene shows at a given time. Pure logic: no
    image, no clock of its own. Times are in milliseconds. */
class StudioAnimator
{
public:
    explicit StudioAnimator (const SceneManifest&);

    void hit (int note, float velocity, double now);

    struct LayerState
    {
        int offset = 0;              ///< Downward shift, in canvas pixels.
        int flashSize = 0;           ///< 0 when there is no impact flash.
        bool flashIsBright = false;
        bool showAlternate = false;
        bool isHeld = false;         ///< In the drummer's hands, so not on the floor.

        bool operator== (const LayerState&) const = default;
    };

    struct Frame
    {
        juce::String pose;
        std::vector<LayerState> layers;  ///< Same order as the manifest.

        bool operator== (const Frame&) const = default;
    };

    /** pixelsPerUnit is the resolution of the canvas relative to the scene. */
    Frame getFrame (double now, int pixelsPerUnit) const;

private:
    struct LayerHit
    {
        double time = -1.0e9;
        float velocity = 0.0f;
        double alternateUntil = -1.0e9;
        int count = 0;
    };

    void strikePose (const juce::String& pose, std::size_t layer, double now);

    const SceneManifest& scene;
    std::vector<LayerHit> hits;
    juce::String activePose;
    std::size_t activeLayer = 0;
    double strikeMs = 0;
    double poseTime = -1.0e9;
};

} // namespace ks
