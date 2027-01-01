#include "ui/studio/StudioAnimator.h"

#include <algorithm>
#include <cmath>

namespace ks
{

namespace
{
    bool contains (const std::vector<int>& notes, int note)
    {
        return std::find (notes.begin(), notes.end(), note) != notes.end();
    }

    constexpr int gesturePriority = 2000;  // Never hides the hit of a visible instrument.
}

StudioAnimator::StudioAnimator (const SceneManifest& s) : scene (s), hits (s.layers.size()) {}

void StudioAnimator::hit (int note, float velocity, double now)
{
    if (velocity <= 0.0f)
        return;

    for (std::size_t i = 0; i < hits.size(); ++i)
    {
        const auto& layer = scene.layers[i];
        const auto isAlternate = contains (layer.alternateNotes, note);

        if (! isAlternate && ! contains (layer.notes, note))
            continue;

        // A closed hi-hat note closes the cymbals at once.
        const auto count = hits[i].count;
        hits[i] = { now, velocity, isAlternate ? now + scene.alternateMs : now, count + 1 };

        if (! layer.poses.isEmpty())
            strikePose (layer.poses[count % layer.poses.size()], layer.priority, now);

        return;
    }

    for (const auto& gesture : scene.gestures)
        if (contains (gesture.notes, note))
            strikePose (gesture.pose, gesturePriority, now);
}

void StudioAnimator::strikePose (const juce::String& pose, int priority, double now)
{
    // The drummer shows one pose at a time: among simultaneous hits, the most
    // spectacular wins. Each instrument still reacts on its own.
    if (now - poseTime <= scene.sameTickMs && priority >= activePriority)
        return;

    activePose = pose;
    activePriority = priority;
    poseTime = now;
}

StudioAnimator::Frame StudioAnimator::getFrame (double now, int pixelsPerUnit) const
{
    Frame frame;
    const auto poseAge = now - poseTime;
    frame.pose = poseAge < scene.strikeMs                      ? activePose
               : poseAge < scene.strikeMs + scene.recoveryMs   ? scene.recoveryPose
                                                               : scene.idlePose;
    frame.layers.resize (hits.size());

    for (std::size_t i = 0; i < hits.size(); ++i)
    {
        const auto& hit = hits[i];
        auto& state = frame.layers[i];
        const auto age = now - hit.time;

        if (age < scene.bounceMs)
        {
            const auto shape = std::sin (age / scene.bounceMs * juce::MathConstants<double>::pi);
            state.offset = juce::roundToInt (shape * scene.layers[i].bounce * pixelsPerUnit * hit.velocity);
        }

        if (age < scene.flashMs && scene.layers[i].target)
        {
            state.flashIsBright = age < scene.flashMs * 0.45;
            const auto units = (state.flashIsBright ? 3.0f : 2.0f) + 3.0f * hit.velocity;
            state.flashSize = juce::roundToInt (units) * pixelsPerUnit;
        }

        state.showAlternate = now < hit.alternateUntil;
    }

    return frame;
}

} // namespace ks
