#pragma once

#include "engine/Kit.h"
#include "ui/pixel/PixelControls.h"
#include "ui/studio/StudioAssets.h"

#include <functional>
#include <vector>

namespace ks
{

/** Inventory card of one instrument. Only shows what is true: the real sound
    name and waveform; functions that do not exist yet are switched off. */
class InstrumentCard final : public juce::Component
{
public:
    static constexpr int width = 198, height = 283;

    explicit InstrumentCard (const Kit&);

    std::function<void()> onClose;
    std::function<void (int midiNote)> onAudition;
    std::function<void (const juce::String&)> onUnavailable;

    /** note must be a note that plays something. */
    void showNote (int note);
    int getNote() const noexcept { return note; }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Image findPicture() const;
    void paintSwitchedOffSlider (juce::Graphics&, const juce::String& label, juce::Point<int> position) const;

    const Kit& kit;
    juce::SharedResourcePointer<StudioAssets> assets;
    int note = -1;
    juce::String title, soundName;
    juce::Image picture;
    std::vector<float> peaks;  ///< One per waveform column, 0..1.

    PixelButton close      { {}, pixel::Icon::close, PixelButton::Style::green };
    PixelButton previous   { {}, pixel::Icon::left, PixelButton::Style::cream };
    PixelButton next       { {}, pixel::Icon::right, PixelButton::Style::cream };
    PixelButton swap       { "Swap", pixel::Icon::swap, PixelButton::Style::orange, 1 };
    PixelButton similar    { "Similar", pixel::Icon::search, PixelButton::Style::cream, 1 };
    PixelButton lock       { "Lock", pixel::Icon::lock, PixelButton::Style::green, 1 };
    PixelButton more       { "More", pixel::Icon::plus, PixelButton::Style::cream, 1 };
};

} // namespace ks
