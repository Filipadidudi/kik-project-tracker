#pragma once

#include "plugin/PluginProcessor.h"
#include "ui/GroovePanel.h"
#include "ui/InstrumentCard.h"
#include "ui/MixPanel.h"
#include "ui/SettingsPanel.h"
#include "ui/pixel/PixelControls.h"
#include "ui/studio/StudioView.h"

#include <array>

namespace ks
{

/** The game screen: top bar, studio, big buttons, and the card or settings on top.

    Everything is laid out on a logical canvas of at least 640 x 418 pixels, then
    enlarged by a factor that gives a whole number of screen pixels, so that the
    pixel art stays sharp. Space left by that rounding enlarges the canvas. */
class PluginEditor final : public juce::AudioProcessorEditor,
                           public juce::FileDragAndDropTarget
{
public:
    explicit PluginEditor (PluginProcessor&);

    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Collects what the audio thread reported and animates the scene. */
    void updateFrame (double nowSeconds);

    /** Opens the card of the instrument playing this note; -1 closes it. */
    void showCard (int note);
    void showSettings (bool);
    void showGroove (bool);
    void showMix (bool);
    void changeRoom (int step);

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void fileDragMove (const juce::StringArray&, int x, int y) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int x, int y) override;

    /** For screenshots: screen pixels per point, instead of asking the display. */
    void setPixelDensity (int density);

    const StudioView& getStudio() const noexcept { return studio; }
    const InstrumentCard& getCard() const noexcept { return card; }
    const SettingsPanel& getSettings() const noexcept { return settings; }
    GroovePanel& getGroove() noexcept { return groovePanel; }
    const MixPanel& getMix() const noexcept { return mixPanel; }

    static constexpr int canvasWidth = 640, canvasHeight = 418;
    static constexpr int minWidth = canvasWidth, minHeight = canvasHeight, maxWidth = 2560, maxHeight = 1672;

private:
    /** The logical canvas: holds all the components and draws the frame. */
    struct Stage final : juce::Component
    {
        void paint (juce::Graphics&) override;
        juce::String roomName;
        juce::Rectangle<int> nameArea, speakerArea;
    };

    /** Short message at the bottom of the studio. */
    struct Toast final : juce::Component
    {
        void paint (juce::Graphics&) override;
        juce::String text;
    };

    /** Draws the resize corner as pixels. */
    struct CornerLook final : juce::LookAndFeel_V4
    {
        void drawCornerResizer (juce::Graphics&, int width, int height, bool isMouseOver, bool isMouseDragging) override;
    };

    static juce::Rectangle<int> getStudioArea (juce::Rectangle<int> canvas);
    float findScale() const;
    void showMessage (const juce::String&);
    void play (int note);
    void showPage (juce::Component&, bool);
    void chooseFile (Instrument);
    void dragMidi();
    /** The note of the instrument that a file dropped here would replace, or -1. */
    int findDropNote (juce::Point<int> position) const;

    PluginProcessor& pluginProcessor;
    CornerLook cornerLook;
    Stage stage;
    StudioView studio;
    InstrumentCard card;
    SettingsPanel settings;
    GroovePanel groovePanel;
    MixPanel mixPanel;
    Toast toast;
    double toastEnd = 0.0;

    PixelButton previousRoom { {}, pixel::Icon::left, PixelButton::Style::green };
    PixelButton nextRoom     { {}, pixel::Icon::right, PixelButton::Style::green };
    PixelButton gear         { {}, pixel::Icon::gear, PixelButton::Style::green };
    PixelSlider masterSlider;
    juce::AudioProcessorValueTreeState::SliderAttachment masterAttachment;

    PixelButton playButton { {}, pixel::Icon::play, PixelButton::Style::green };
    PixelButton newKit     { "New Kit", pixel::Icon::dice, PixelButton::Style::orange };
    PixelButton groove     { "Groove", pixel::Icon::groove, PixelButton::Style::cream };
    PixelButton match      { "Match", pixel::Icon::search, PixelButton::Style::cream };
    PixelButton mix        { "Mix", pixel::Icon::mixer, PixelButton::Style::cream };
    PixelButton midi       { "MIDI", pixel::Icon::midi, PixelButton::Style::cream };

    std::unique_ptr<juce::FileChooser> fileChooser;
    int pixelDensity = 0;  ///< 0: ask the display.
    float scale = 1.0f;
    double lastFrameTime = 0.0;
    juce::VBlankAttachment vblank;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};

} // namespace ks
