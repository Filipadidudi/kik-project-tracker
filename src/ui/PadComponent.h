#pragma once

#include "core/Instrument.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace ks
{

/** One clickable pad that lights up when its instrument plays. */
class PadComponent final : public juce::Component
{
public:
    explicit PadComponent (Instrument);

    std::function<void (Instrument)> onHit;

    /** Lights the pad according to the velocity (0..1). */
    void flash (float velocity);

    /** Fades the light. Call once per frame. */
    void advance (double elapsedSeconds);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    Instrument instrument;
    juce::String noteName;
    float brightness = 0.0f;
};

} // namespace ks
