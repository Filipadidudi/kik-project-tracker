#pragma once

#include <juce_graphics/juce_graphics.h>

#include <map>
#include <optional>
#include <vector>

namespace ks
{

/** Description of the studio scene, read from scene.json (see
    assets/studio/README.md). Coordinates are in scene units. */
struct SceneManifest
{
    struct Layer
    {
        juce::String id;
        juce::Rectangle<int> area;
        std::optional<juce::Point<int>> target;  ///< Where the stick lands.
        juce::StringArray poses;                 ///< Drummer poses when hit, used in turn.
        std::vector<int> notes;                  ///< The first one is played by a click.
        juce::String alternate;                  ///< Sprite shown after alternateNotes (open hi-hat).
        std::vector<int> alternateNotes;
        int bounce = 3;
        int priority = 1000;                     ///< Lowest wins when hits coincide.
        bool isAvatar = false;
    };

    /** Drummer movement for sounds that have no visible instrument. */
    struct Gesture
    {
        juce::String pose;
        std::vector<int> notes;
    };

    struct Room
    {
        juce::String id, name;
    };

    int width = 0, height = 0;
    juce::String idlePose, recoveryPose;
    std::map<juce::String, juce::Path> frontAreas; ///< By pose: part drawn over the drums.
    std::vector<Layer> layers;       ///< Back to front.
    std::vector<Gesture> gestures;
    std::vector<Room> rooms;
    double strikeMs = 85, recoveryMs = 85, flashMs = 125, bounceMs = 90, alternateMs = 220, sameTickMs = 35;

    /** Every pose the scene can show, without duplicates. */
    juce::StringArray getPoses() const;

    /** Returns nullopt when the text is not a usable scene. */
    static std::optional<SceneManifest> parse (const juce::String& json);
};

} // namespace ks
