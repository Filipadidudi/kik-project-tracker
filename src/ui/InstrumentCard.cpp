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

    juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }

    /** The instrument that shares the same object in the studio. */
    std::optional<Instrument> findPartner (Instrument instrument)
    {
        using Pair = std::pair<Instrument, Instrument>;

        for (const auto& [a, b] : { Pair { Instrument::snare, Instrument::rim }, Pair { Instrument::closedHat, Instrument::openHat } })
        {
            if (instrument == a) return b;
            if (instrument == b) return a;
        }

        return std::nullopt;
    }
}

InstrumentCard::InstrumentCard (PluginProcessor& p) : pluginProcessor (p)
{
    setTitle ("Fiche instrument");

    for (auto* child : std::initializer_list<juce::Component*> { &close, &partner, &previous, &next, &swap, &similar, &volume, &pitch,
                                                                 &choose, &original, &pan, &mute, &solo, &direct, &lock, &more })
        addAndMakeVisible (child);

    close.setTitle ("Fermer");
    close.onClick = [this] { if (onClose) onClose(); };

    partner.onClick = [this]
    {
        const auto other = getInfo (*findPartner (instrument)).mainNote;
        showNote (other);
        if (onAudition) onAudition (other);
    };

    previous.setTitle (utf8 ("Son pr\xc3\xa9" "c\xc3\xa9" "dent"));
    next.setTitle ("Son suivant");
    previous.onClick = [this] { browse (SampleSlots::Browse::previous); };
    next.onClick = [this] { browse (SampleSlots::Browse::next); };
    swap.onClick = [this] { browse (SampleSlots::Browse::random); };

    choose.setTitle ("Choisir un fichier");
    choose.onClick = [this] { if (onChooseFile) onChooseFile (instrument); };
    original.setTitle ("Remettre le son d'origine");
    original.onClick = [this]
    {
        pluginProcessor.getSamples().restoreBuiltIn (instrument);
        pluginProcessor.markProjectChanged();
        playsNextSound = true;
        update();
    };
    more.onClick = [this] { showMore (! isShowingMore); };

    for (auto* slider : { &volume, &pitch, &pan })
        slider->onMessage = [this] (const juce::String& text) { if (onMessage) onMessage (text); };

    for (auto* button : { &similar, &lock })
    {
        button->setTitle (button->getButtonText() + " (phase 2)");
        button->setOnCard (true);
        button->setSwitchedOff (true);
        button->onClick = [this, button] { if (onMessage) onMessage (button->getButtonText() + " : phase 2"); };
    }

    showMore (false);
}

void InstrumentCard::browse (SampleSlots::Browse direction)
{
    auto& samples = pluginProcessor.getSamples();

    // Nothing to browse yet, or the folder is gone: ask for a file first.
    if (! samples.hasUserFile (instrument) || sound->isMissing)
    {
        if (onChooseFile) onChooseFile (instrument);
        return;
    }

    playsNextSound = true;
    samples.browse (instrument, direction);
}

void InstrumentCard::showMore (bool shouldShow)
{
    isShowingMore = shouldShow;
    more.setButtonText (shouldShow ? "Retour" : "More");
    more.setIcon (shouldShow ? pixel::Icon::left : pixel::Icon::plus);

    for (auto* child : std::initializer_list<juce::Component*> { &swap, &similar, &volume, &pitch })
        child->setVisible (! shouldShow);

    for (auto* child : std::initializer_list<juce::Component*> { &choose, &original, &pan, &mute, &solo, &direct })
        child->setVisible (shouldShow);

    repaint();
}

void InstrumentCard::showNote (int newNote)
{
    const auto target = targetForNote (newNote);

    if (! target)
        return;

    note = newNote;
    instrument = target->instrument;
    title = getInfo (instrument).label;
    picture = findPicture();
    playsNextSound = false;

    const auto other = findPartner (instrument);
    partner.setVisible (other.has_value());

    if (other)
        partner.setButtonText (juce::String (getInfo (*other).label).upToFirstOccurrenceOf (" ", false, false));

    for (auto* slider : { &volume, &pitch, &pan })      slider->connect (pluginProcessor, instrument);
    for (auto* toggle : { &mute, &solo, &direct })      toggle->connect (pluginProcessor, instrument);

    readSound();
}

void InstrumentCard::update()
{
    if (note < 0 || pluginProcessor.getSamples().get (instrument) == sound)
        return;

    readSound();

    if (playsNextSound && onAudition)
        onAudition (note);

    playsNextSound = false;
}

void InstrumentCard::readSound()
{
    sound = pluginProcessor.getSamples().get (instrument);

    // Loudest sample of each column, relative to the peak of the sound.
    const auto length = sound->audio.getNumSamples();
    const auto peak = length > 0 ? sound->audio.getMagnitude (0, length) : 0.0f;
    const auto columns = (waveformArea.getWidth() - 12) / columnSpacing;
    peaks.assign (static_cast<std::size_t> (columns), 0.0f);

    for (int i = 0; i < columns && peak > 0.0f; ++i)
    {
        const auto start = static_cast<int> (static_cast<juce::int64> (i) * length / columns);
        const auto end = juce::jmin (length, juce::jmax (start + 1, static_cast<int> (static_cast<juce::int64> (i + 1) * length / columns)));
        peaks[static_cast<std::size_t> (i)] = sound->audio.getMagnitude (start, end - start) / peak;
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
    paintSheet (g, getLocalBounds(), title);

    if (picture.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (picture, pictureArea.toFloat(), juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }

    if (sound != nullptr)
    {
        // Long file names are common: use the small size rather than cut them.
        const auto nameSize = pixel::getTextWidth (sound->name, 2) <= 126 ? 2 : 1;
        pixel::drawText (g, pixel::shortenToFit (sound->name, nameSize, 126), { 61, nameSize == 2 ? 43 : 47 }, nameSize, theme::outline);
        pixel::drawText (g, sound->isMissing ? juce::String ("Introuvable") : title, { 61, 63 }, 1, sound->isMissing ? theme::orangeShade : theme::green);
    }

    g.setColour (theme::background);
    g.fillRect (waveformArea);
    g.setColour (theme::greenLight);

    for (std::size_t i = 0; i < peaks.size(); ++i)
    {
        const auto half = juce::roundToInt (peaks[i] * static_cast<float> (waveformArea.getHeight() / 2 - 2));
        g.fillRect (waveformArea.getX() + 6 + static_cast<int> (i) * columnSpacing, waveformArea.getCentreY() - half, 1, 2 * half + 1);
    }

    const auto drawLabel = [&] (const juce::String& text, int x, int y, bool isOff)
    {
        pixel::drawText (g, text, { x, y }, 1, isOff ? theme::creamShade : theme::outline);

        if (isOff)
        {
            g.setColour (theme::cream.interpolatedWith (theme::creamShade, 0.45f));
            g.fillRect (x, y + 13, 78, 6);
        }
    };

    if (isShowingMore)
    {
        drawLabel ("Pan", 10, 184, false);
        drawLabel ("Sortie", 102, 184, false);
    }
    else
    {
        drawLabel ("Volume", 10, 192, false);
        drawLabel ("Tone", 105, 192, true);
        drawLabel ("Room", 10, 221, true);
        drawLabel ("Pitch", 105, 221, false);
    }
}

void InstrumentCard::resized()
{
    close.setBounds (164, 5, 25, 25);
    partner.setBounds (140, 58, 46, 18);
    previous.setBounds (60, 77, 50, 27);
    next.setBounds (117, 77, 68, 27);

    swap.setBounds (8, 148, 86, 36);
    similar.setBounds (100, 148, 86, 36);
    volume.setBounds (10, 201, 78, 15);
    pitch.setBounds (105, 230, 78, 15);

    choose.setBounds (8, 146, 86, 32);
    original.setBounds (100, 146, 86, 32);
    pan.setBounds (10, 198, 78, 15);
    direct.setBounds (100, 194, 86, 25);
    mute.setBounds (8, 222, 86, 23);
    solo.setBounds (100, 222, 86, 23);

    lock.setBounds (8, 248, 86, 27);
    more.setBounds (100, 248, 86, 27);
}

void InstrumentCard::mouseDown (const juce::MouseEvent& e)
{
    const auto position = e.getPosition();

    if ((waveformArea.contains (position) || pictureArea.contains (position)) && onAudition)
        onAudition (note);
    else if (! isShowingMore && onMessage
             && (juce::Rectangle<int> (105, 190, 80, 25).contains (position) || juce::Rectangle<int> (10, 219, 80, 25).contains (position)))
        onMessage ("Tone et Room : phase 3");
}

} // namespace ks
