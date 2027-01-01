#include "ui/SettingsPanel.h"

#include "ui/Theme.h"

namespace ks
{

SettingsPanel::SettingsPanel()
{
    setTitle (juce::String::fromUTF8 ("R\xc3\xa9glages"));
    close.setTitle ("Fermer");
    close.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (close);
}

juce::Rectangle<int> SettingsPanel::getRow (std::size_t instrument)
{
    const auto i = static_cast<int> (instrument);
    return { 12 + (i / 7) * 130, 58 + (i % 7) * 20, 124, 17 };
}

int SettingsPanel::findRow (juce::Point<int> position) const
{
    for (std::size_t i = 0; i < numInstruments; ++i)
        if (getRow (i).contains (position))
            return static_cast<int> (i);
    return -1;
}

void SettingsPanel::update (const LiveStatus& status)
{
    const auto text = status.hostProvidesTempo.load() ? juce::String (status.bpm.load(), 1) + " BPM" : juce::String ("Aucun");

    if (text != tempo)
    {
        tempo = text;
        repaint();
    }
}

void SettingsPanel::paint (juce::Graphics& g)
{
    const auto sheet = getLocalBounds().withTrimmedRight (4).withTrimmedBottom (4);
    pixel::fillNotched (g, sheet.translated (4, 4), theme::outline);
    pixel::fillNotched (g, sheet, theme::outline);
    g.setColour (theme::cream);
    g.fillRect (sheet.reduced (2));
    g.setColour (theme::background);
    g.fillRect (sheet.reduced (3).withHeight (32));
    pixel::drawText (g, getTitle(), { 12, 14 }, 2, theme::cream);

    pixel::drawText (g, "Notes MIDI : clique pour jouer", { 12, 44 }, 1, theme::green);

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto& info = getInfo (instrumentAt (i));
        const auto row = getRow (i);
        const auto hovered = static_cast<int> (i) == hoveredRow;
        pixel::fillNotched (g, row, hovered ? theme::orange : theme::cream.interpolatedWith (theme::creamShade, 0.35f));
        pixel::drawText (g, info.label, { row.getX() + 6, row.getY() + 5 }, 1, theme::outline);

        // Ableton Live calls note 60 "C3".
        const auto name = juce::MidiMessage::getMidiNoteName (info.mainNote, true, true, 3);
        pixel::drawText (g, name, { row.getRight() - 6 - pixel::getTextWidth (name, 1), row.getY() + 5 }, 1, hovered ? theme::outline : theme::green);
    }

    const auto column = 284;
    pixel::drawText (g, "Tempo du DAW", { column, 44 }, 1, theme::green);
    pixel::drawText (g, tempo, { column, 58 }, 2, theme::outline);
    pixel::drawText (g, "Tes sons", { column, 88 }, 1, theme::green);
    pixel::drawText (g, "Glisse un fichier", { column, 101 }, 1, theme::outline);
    pixel::drawText (g, "sur un instrument", { column, 112 }, 1, theme::outline);
    pixel::drawText (g, juce::String::fromUTF8 ("Biblioth\xc3\xa8que"), { column, 132 }, 1, theme::green);
    pixel::drawText (g, "Phase 2", { column, 145 }, 1, theme::outline);
    pixel::drawText (g, "Version", { column, 166 }, 1, theme::green);
    pixel::drawText (g, KS_VERSION_STRING, { column, 179 }, 1, theme::outline);
}

void SettingsPanel::resized()
{
    close.setBounds (width - 36, 6, 27, 27);
}

void SettingsPanel::mouseDown (const juce::MouseEvent& e)
{
    if (const auto row = findRow (e.getPosition()); row >= 0 && onAudition)
        onAudition (getInfo (instrumentAt (static_cast<std::size_t> (row))).mainNote);
}

void SettingsPanel::mouseMove (const juce::MouseEvent& e)
{
    if (const auto row = findRow (e.getPosition()); row != hoveredRow)
    {
        hoveredRow = row;
        repaint();
    }
}

void SettingsPanel::mouseExit (const juce::MouseEvent&)
{
    hoveredRow = -1;
    repaint();
}

} // namespace ks
