#include "ui/InstrumentCard.h"

#include "ui/Theme.h"

#include <algorithm>

namespace ks
{

namespace
{
    const juce::Rectangle<int> waveformArea { 9, 111, 176, 27 };
    const juce::Rectangle<int> pictureArea { 10, 36, 40, 58 };
    constexpr int columnSpacing = 2;
}

InstrumentCard::InstrumentCard (const Kit& k) : kit (k)
{
    setTitle ("Fiche instrument");

    close.setTitle ("Fermer");
    close.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (close);

    const auto switchOff = [this] (PixelButton& button, const juce::String& name, const juce::String& arrival)
    {
        button.setTitle (name + " (" + arrival + ")");
        button.setOnCard (true);
        button.setSwitchedOff (true);
        button.onClick = [this, text = name + " : " + arrival] { if (onUnavailable) onUnavailable (text); };
        addAndMakeVisible (button);
    };

    switchOff (previous, juce::String::fromUTF8 ("Son pr\xc3\xa9" "c\xc3\xa9" "dent"), "phase 2");
    switchOff (next, "Son suivant", "phase 2");
    switchOff (swap, "Swap", "phase 2");
    switchOff (similar, "Similar", "phase 2");
    switchOff (lock, "Lock", "phase 2");
    switchOff (more, "More", "phase 1");
}

void InstrumentCard::showNote (int newNote)
{
    const auto target = targetForNote (newNote);

    if (! target)
        return;

    note = newNote;
    const auto& sample = kit[target->instrument];
    title = getInfo (target->instrument).label;
    soundName = sample.name;
    picture = findPicture();

    // Loudest sample of each column, relative to the peak of the sound.
    const auto length = sample.audio.getNumSamples();
    const auto peak = sample.audio.getMagnitude (0, length);
    const auto columns = (waveformArea.getWidth() - 12) / columnSpacing;
    peaks.assign (static_cast<std::size_t> (columns), 0.0f);

    for (int i = 0; i < columns && peak > 0.0f; ++i)
    {
        const auto start = static_cast<int> (static_cast<juce::int64> (i) * length / columns);
        const auto end = static_cast<int> (static_cast<juce::int64> (i + 1) * length / columns);
        peaks[static_cast<std::size_t> (i)] = sample.audio.getMagnitude (start, end - start) / peak;
    }

    repaint();
}

juce::Image InstrumentCard::findPicture() const
{
    const auto has = [this] (const std::vector<int>& notes) { return std::find (notes.begin(), notes.end(), note) != notes.end(); };

    for (const auto& layer : assets->getScene().layers)
    {
        if (has (layer.alternateNotes)) return assets->getSprite (layer.alternate);
        if (has (layer.notes))          return layer.isAvatar ? assets->getPose (layer.poses[0]) : assets->getSprite (layer.id);
    }

    return {};
}

void InstrumentCard::paint (juce::Graphics& g)
{
    // Hard shadow, outline, cream sheet, green title bar.
    const auto sheet = getLocalBounds().withTrimmedRight (4).withTrimmedBottom (4);
    pixel::fillNotched (g, sheet.translated (4, 4), theme::outline);
    pixel::fillNotched (g, sheet, theme::outline);
    g.setColour (theme::cream);
    g.fillRect (sheet.reduced (2));
    g.setColour (theme::background);
    g.fillRect (sheet.reduced (3).withHeight (28));
    pixel::drawText (g, title, { 10, 10 }, 2, theme::cream);

    if (picture.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (picture, pictureArea.toFloat(), juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }

    pixel::drawText (g, pixel::shortenToFit (soundName, 2, 126), { 61, 47 }, 2, theme::outline);
    pixel::drawText (g, title, { 61, 65 }, 1, theme::green);

    g.setColour (theme::background);
    g.fillRect (waveformArea);
    g.setColour (theme::greenLight);

    for (std::size_t i = 0; i < peaks.size(); ++i)
    {
        const auto half = juce::roundToInt (peaks[i] * static_cast<float> (waveformArea.getHeight() / 2 - 2));
        g.fillRect (waveformArea.getX() + 6 + static_cast<int> (i) * columnSpacing, waveformArea.getCentreY() - half, 1, 2 * half + 1);
    }

    paintSwitchedOffSlider (g, "Volume", { 10, 192 });
    paintSwitchedOffSlider (g, "Tone", { 105, 192 });
    paintSwitchedOffSlider (g, "Room", { 10, 221 });
    paintSwitchedOffSlider (g, "Pitch", { 105, 221 });
}

void InstrumentCard::paintSwitchedOffSlider (juce::Graphics& g, const juce::String& label, juce::Point<int> position) const
{
    pixel::drawText (g, label, position, 1, theme::creamShade);
    g.setColour (theme::cream.interpolatedWith (theme::creamShade, 0.45f));
    g.fillRect (position.x, position.y + 13, 78, 6);
}

void InstrumentCard::resized()
{
    close.setBounds (164, 5, 25, 25);
    previous.setBounds (60, 77, 50, 27);
    next.setBounds (117, 77, 68, 27);
    swap.setBounds (8, 148, 86, 36);
    similar.setBounds (100, 148, 86, 36);
    lock.setBounds (8, 248, 86, 27);
    more.setBounds (100, 248, 86, 27);
}

void InstrumentCard::mouseDown (const juce::MouseEvent& e)
{
    if ((waveformArea.contains (e.getPosition()) || pictureArea.contains (e.getPosition())) && onAudition)
        onAudition (note);
    else if (e.y > 190 && e.y < 246 && onUnavailable)
        onUnavailable (juce::String::fromUTF8 ("Volume, pitch : phase 1 - Tone, Room : phase 3"));
}

} // namespace ks
