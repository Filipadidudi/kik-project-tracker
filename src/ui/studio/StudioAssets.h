#pragma once

#include "ui/studio/SceneManifest.h"

#include <map>

namespace ks
{

/** Scene description and decoded images, shared by all open editors through
    juce::SharedResourcePointer. Message thread only. */
class StudioAssets
{
public:
    /** Canvas pixels per scene unit. The sprites are drawn about twice as large
        as they appear in the scene, so 2 keeps their detail. */
    static constexpr int scale = 2;

    StudioAssets();

    const SceneManifest& getScene() const noexcept { return scene; }

    /** Images ready to be drawn 1:1 on the canvas. Null if the file is missing. */
    juce::Image getPose (const juce::String& pose) const;
    /** The part of the pose to draw over the drums. Null for most poses. */
    juce::Image getPoseFront (const juce::String& pose) const;
    juce::Image getSprite (const juce::String& id) const;
    juce::Image getRoom (const juce::String& id);

private:
    SceneManifest scene;
    std::map<juce::String, juce::Image> poses, poseFronts, sprites, rooms;
};

} // namespace ks
