#include "engine/PlaceholderKit.h"
#include "ui/PluginEditor.h"

namespace ks
{

struct InterfaceTests final : juce::UnitTest
{
    InterfaceTests() : UnitTest ("Interface", "KikSnare") {}

    static int countPixels (const juce::Image& image, juce::Colour colour)
    {
        int count = 0;
        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
                count += image.getPixelAt (x, y) == colour ? 1 : 0;
        return count;
    }

    static int inkOf (const juce::String& text)
    {
        juce::Image image (juce::Image::ARGB, 40, 20, true, juce::SoftwareImageType());
        juce::Graphics g (image);
        pixel::drawText (g, text, { 2, 6 }, 1, juce::Colours::white);
        return countPixels (image, juce::Colours::white);
    }

    /** Presses the left button on whatever is at this point of the editor. */
    static void press (PluginEditor& editor, juce::Point<int> position)
    {
        if (auto* target = editor.getComponentAt (position))
        {
            const auto local = target->getLocalPoint (&editor, position.toFloat());
            const auto now = juce::Time::getCurrentTime();
            target->mouseDown ({ juce::Desktop::getInstance().getMainMouseSource(), local, juce::ModifierKeys::leftButtonModifier,
                                 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, target, target, now, local, now, 1, false });
        }
    }

    void runTest() override
    {
        const auto utf8 = [] (const char* text) { return juce::String::fromUTF8 (text); };

        beginTest ("The bitmap font is case-blind and draws French accents");
        {
            expectEquals (inkOf ("abc"), inkOf ("ABC"));
            expectEquals (inkOf (" "), 0);
            for (const auto* text : { "\xc3\xa9", "\xc3\xa8", "\xc3\xaa", "\xc3\x89" })
                expectGreaterThan (inkOf (utf8 (text)), inkOf ("e"), utf8 (text));
            expectGreaterThan (inkOf (utf8 ("\xc3\xa0")), inkOf ("a"));
            expectEquals (pixel::shortenToFit ("Kick", 1, 100), juce::String ("Kick"));
            const auto shortened = pixel::shortenToFit ("A very long sound name", 1, 60);
            expect (shortened.endsWith ("...") && pixel::getTextWidth (shortened, 1) <= 60);
        }

        beginTest ("Pixels stay whole at any window size");
        for (const int density : { 1, 2 })
            for (const auto& size : { juce::Point<int> (640, 418), { 960, 627 }, { 1111, 777 }, { 2560, 1672 } })
            {
                PluginProcessor processor;
                PluginEditor editor (processor);
                editor.setPixelDensity (density);
                editor.setSize (size.x, size.y);
                const auto factor = editor.getLocalArea (&editor.getStudio(), juce::Rectangle<int> (0, 0, 100, 100)).getWidth() * density;
                expectEquals (factor % 100, 0, juce::String (size.x) + " at density " + juce::String (density));
                expect (editor.getLocalBounds().contains (editor.getLocalArea (&editor.getStudio(), editor.getStudio().getLocalBounds())));
            }

        beginTest ("The card shows the instrument; card and settings replace each other");
        {
            PluginProcessor processor;
            PluginEditor editor (processor);
            expect (! editor.getCard().isVisible() && ! editor.getSettings().isVisible());
            editor.showCard (38);
            expect (editor.getCard().isVisible());
            expectEquals (editor.getCard().getNote(), 38);
            editor.showSettings (true);
            expect (! editor.getCard().isVisible() && editor.getSettings().isVisible());
            editor.showCard (36);
            expect (editor.getCard().isVisible() && ! editor.getSettings().isVisible());
            editor.showCard (-1);
            expect (! editor.getCard().isVisible());
        }

        beginTest ("One click on an instrument plays it and opens its card; one beside closes it");
        {
            PluginProcessor processor;
            processor.prepareToPlay (48000.0, 256);
            PluginEditor editor (processor);
            editor.setPixelDensity (2);
            editor.setVisible (true); // Hidden components receive no clicks.
            const auto& studio = editor.getStudio();
            const auto at = [&] (int x, int y) { return editor.getLocalPoint (&studio, studio.sceneToLocal ({ x, y })); };

            press (editor, at (426, 231));
            expect (editor.getCard().isVisible());
            expectEquals (editor.getCard().getNote(), 38);

            juce::AudioBuffer<float> buffer (2, 256);
            juce::MidiBuffer midi;
            processor.processBlock (buffer, midi);
            HitEvent played {};
            expect (processor.popHit (played) && played.note == 38);
            expectGreaterThan (buffer.getMagnitude (0, 256), 0.0f);

            press (editor, at (5, 200));
            expect (! editor.getCard().isVisible());
        }

        beginTest ("Rooms go round in both directions and are saved");
        {
            PluginProcessor processor;
            PluginEditor editor (processor);
            const auto first = editor.getStudio().getRoom().id;
            editor.changeRoom (-1);
            expectEquals (processor.getStudioRoom(), juce::String ("garage"));
            for (int i = 0; i < 5; ++i) editor.changeRoom (1);
            expectEquals (editor.getStudio().getRoom().id, first); // From the last room, 1 + 4 steps.
            expectEquals (processor.getStudioRoom(), editor.getStudio().getRoom().id);
        }

        beginTest ("Every instrument has a card, a sound name and a row in the settings");
        {
            const auto kit = createPlaceholderKit();
            InstrumentCard card (*kit);
            card.setSize (InstrumentCard::width, InstrumentCard::height);

            for (std::size_t i = 0; i < numInstruments; ++i)
            {
                const auto instrument = instrumentAt (i);
                expect ((*kit)[instrument].name.isNotEmpty());
                card.showNote (getInfo (instrument).mainNote);
                expectEquals (card.getNote(), getInfo (instrument).mainNote);
                expect (juce::Rectangle<int> (SettingsPanel::width, SettingsPanel::height).contains (SettingsPanel::getRow (i)));
            }

            card.showNote (0); // Plays nothing: ignored.
            expectEquals (card.getNote(), getInfo (instrumentAt (numInstruments - 1)).mainNote);
        }
    }
};

static InterfaceTests interfaceTests;

} // namespace ks
