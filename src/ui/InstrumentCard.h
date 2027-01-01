#pragma once

#include "ui/ChannelControls.h"
#include "ui/studio/StudioAssets.h"

#include <functional>
#include <optional>
#include <vector>

namespace ks
{

/** Inventory card of one instrument: its sound, its waveform and its settings.
    Functions that do not exist yet are switched off. */
class InstrumentCard final : public juce::Component
{
public:
    static constexpr int width = 198, height = 283;

    explicit InstrumentCard (PluginProcessor&);

    std::function<void()> onClose;
    std::function<void (int midiNote)> onAudition;
    std::function<void (const juce::String&)> onMessage;
    /** The user wants to pick a file for this instrument. */
    std::function<void (Instrument)> onChooseFile;

    /** note must be a note that plays something. */
    void showNote (int note);
    int getNote() const noexcept { return note; }
    Instrument getInstrument() const noexcept { return instrument; }

    /** Shows the new sound if it was replaced, and plays it if this card asked. */
    void update();

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    juce::Image findPicture() const;
    void readSound();
    void browse (SampleSlots::Browse);
    void showMore (bool);

    PluginProcessor& pluginProcessor;
    juce::SharedResourcePointer<StudioAssets> assets;
    int note = -1;
    Instrument instrument = Instrument::kick;
    std::shared_ptr<const SampleData> sound;
    bool playsNextSound = false, isShowingMore = false;
    juce::String title;
    juce::Image picture;
    std::vector<float> peaks;  ///< One per waveform column, 0..1.

    PixelButton close      { {}, pixel::Icon::close, PixelButton::Style::green };
    PixelButton partner    { {}, std::nullopt, PixelButton::Style::cream, 1 };
    PixelButton previous   { {}, pixel::Icon::left, PixelButton::Style::cream };
    PixelButton next       { {}, pixel::Icon::right, PixelButton::Style::cream };

    PixelButton swap       { "Swap", pixel::Icon::swap, PixelButton::Style::orange, 1 };
    PixelButton similar    { "Similar", pixel::Icon::search, PixelButton::Style::cream, 1 };
    ChannelSlider volume   { ParamIDs::Channel::volume, false };
    ChannelSlider pitch    { ParamIDs::Channel::pitch, false };

    PixelButton choose     { "Fichier", std::nullopt, PixelButton::Style::cream, 1 };
    PixelButton original   { "D'origine", std::nullopt, PixelButton::Style::cream, 1 };
    ChannelSlider pan      { ParamIDs::Channel::pan, false };
    ChannelToggle mute     { ParamIDs::Channel::mute, "Mute" };
    ChannelToggle solo     { ParamIDs::Channel::solo, "Solo" };
    ChannelToggle direct   { ParamIDs::Channel::direct, juce::String::fromUTF8 ("S\xc3\xa9" "par\xc3\xa9" "e") };

    PixelButton lock       { "Lock", pixel::Icon::lock, PixelButton::Style::green, 1 };
    PixelButton more       { "More", pixel::Icon::plus, PixelButton::Style::cream, 1 };
};

} // namespace ks
