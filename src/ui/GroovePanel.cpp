#include "ui/GroovePanel.h"

#include "ui/Theme.h"

namespace ks
{

namespace
{
    constexpr int rowHeight = 15, rowsTop = 38, gridLeft = 82, cellWidth = 31, beatGap = 5;
    constexpr int footerTop = rowsTop + static_cast<int> (numInstruments) * rowHeight + 7;
}

GroovePanel::GroovePanel (PluginProcessor& p) : pluginProcessor (p), pattern (p.getPattern()), undoPattern (pattern)
{
    setTitle ("Groove");

    for (auto* child : { &close, &previousPreset, &nextPreset, &addBar, &removeBar, &clear, &undo })
        addAndMakeVisible (child);

    for (int i = 0; i < Pattern::maxBars; ++i)
    {
        auto& button = barButtons[static_cast<std::size_t> (i)];
        button = std::make_unique<PixelButton> (juce::String (i + 1), std::nullopt, PixelButton::Style::cream, 1);
        button->setTitle ("Mesure " + juce::String (i + 1));
        button->onClick = [this, i] { showBar (i); };
        addAndMakeVisible (*button);
    }

    const auto stepPreset = [this] (int direction)
    {
        const auto& presets = Pattern::getPresets();
        const auto count = static_cast<int> (presets.size());
        int current = direction > 0 ? -1 : count;

        for (int i = 0; i < count; ++i)
            if (presets[static_cast<std::size_t> (i)].name == pattern.name)
                current = i;

        replace (presets[static_cast<std::size_t> ((current + direction + count) % count)]);
    };

    close.setTitle ("Fermer");
    close.onClick = [this] { if (onClose) onClose(); };
    previousPreset.setTitle (juce::String::fromUTF8 ("Groove pr\xc3\xa9" "c\xc3\xa9" "dent"));
    previousPreset.onClick = [stepPreset] { stepPreset (-1); };
    nextPreset.setTitle ("Groove suivant");
    nextPreset.onClick = [stepPreset] { stepPreset (1); };

    addBar.setTitle ("Ajouter une mesure");
    addBar.onClick = [this]
    {
        auto changed = pattern;
        changed.addBar (shownBar);
        replace (changed);
        showBar (pattern.bars - 1);
    };
    removeBar.setTitle (juce::String::fromUTF8 ("Retirer la derni\xc3\xa8re mesure"));
    removeBar.onClick = [this]
    {
        auto changed = pattern;
        changed.removeLastBar();
        replace (changed);
    };
    clear.onClick = [this]
    {
        auto changed = pattern;
        changed.velocities = {};
        replace (changed);
    };
    undo.onClick = [this] { replace (Pattern (undoPattern)); };

    showBar (0);
}

juce::Rectangle<int> GroovePanel::getCell (Instrument instrument, int step)
{
    return { gridLeft + step * cellWidth + step / 4 * beatGap, rowsTop + static_cast<int> (indexOf (instrument)) * rowHeight, cellWidth, rowHeight };
}

std::optional<Instrument> GroovePanel::getInstrumentAt (juce::Point<int> position) const
{
    const auto row = (position.y - rowsTop) / rowHeight;

    if (position.x < 8 || position.x >= width - 8 || position.y < rowsTop || row >= static_cast<int> (numInstruments))
        return std::nullopt;

    return instrumentAt (static_cast<std::size_t> (row));
}

std::optional<GroovePanel::Cell> GroovePanel::findCell (juce::Point<int> position) const
{
    if (const auto instrument = getInstrumentAt (position))
        for (int step = 0; step < Pattern::stepsPerBar; ++step)
            if (getCell (*instrument, step).contains (position))
                return Cell { *instrument, shownBar * Pattern::stepsPerBar + step };

    return std::nullopt;
}

void GroovePanel::edit (const Pattern& changed)
{
    pattern = changed;
    pluginProcessor.setPattern (pattern);
    pluginProcessor.markProjectChanged();
    repaint();
}

void GroovePanel::replace (const Pattern& changed)
{
    if (changed == pattern)
        return;

    undoPattern = pattern;
    edit (changed);
    showBar (juce::jmin (shownBar, pattern.bars - 1));
}

void GroovePanel::showBar (int bar)
{
    shownBar = bar;

    for (int i = 0; i < Pattern::maxBars; ++i)
    {
        barButtons[static_cast<std::size_t> (i)]->setVisible (i < pattern.bars);
        barButtons[static_cast<std::size_t> (i)]->setToggleState (i == bar, juce::dontSendNotification);
    }

    repaint();
}

void GroovePanel::update()
{
    if (auto current = pluginProcessor.getPattern(); current != pattern) // A project was loaded.
    {
        undoPattern = pattern = std::move (current);
        showBar (juce::jmin (shownBar, pattern.bars - 1));
    }

    const auto& status = pluginProcessor.getStatus();
    const auto step = status.currentStep.load();
    const auto bpm = status.bpm.load();
    const auto text = bpm > 0.0 ? juce::String (bpm, 1) + " BPM" : juce::String();

    if (step != playingStep || text != tempo)
    {
        playingStep = step;
        tempo = text;
        repaint();
    }
}

void GroovePanel::mouseDown (const juce::MouseEvent& e)
{
    isPainting = false;
    const auto instrument = getInstrumentAt (e.getPosition());

    if (! instrument)
        return;

    const auto cell = findCell (e.getPosition());

    if (! cell)
    {
        if (e.x < gridLeft && onAudition) // The name of the row.
            onAudition (getInfo (*instrument).mainNote);
        return;
    }

    const auto current = pattern.at (cell->instrument, cell->step);

    if (e.mods.isPopupMenu()) // Right click: how hard.
    {
        paintedVelocity = current == 0 || current == Pattern::accent ? Pattern::ghost
                        : current < Pattern::normal                  ? Pattern::normal
                                                                     : Pattern::accent;
    }
    else
    {
        paintedVelocity = current == 0 ? Pattern::normal : std::uint8_t { 0 };
    }

    undoPattern = pattern;
    isPainting = true;
    auto changed = pattern;
    changed.at (cell->instrument, cell->step) = paintedVelocity;
    edit (changed);

    // While it plays, the groove itself is the best preview.
    if (paintedVelocity > 0 && ! pluginProcessor.isSequencerRunning() && onAudition)
        onAudition (getInfo (cell->instrument).mainNote);
}

void GroovePanel::mouseDrag (const juce::MouseEvent& e)
{
    if (! isPainting)
        return;

    if (const auto cell = findCell (e.getPosition()); cell && pattern.at (cell->instrument, cell->step) != paintedVelocity)
    {
        auto changed = pattern;
        changed.at (cell->instrument, cell->step) = paintedVelocity;
        edit (changed);
    }
}

void GroovePanel::paint (juce::Graphics& g)
{
    paintSheet (g, getLocalBounds(), getTitle());
    pixel::drawCentredText (g, pattern.name.isNotEmpty() ? pattern.name : juce::String ("Perso"), { 232, 3, 130, 28 }, 2, theme::cream);
    pixel::drawText (g, tempo, { 470, 14 }, 1, theme::greenLight);

    const auto firstStep = shownBar * Pattern::stepsPerBar;

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto instrument = instrumentAt (i);
        pixel::drawText (g, getInfo (instrument).label, { 12, getCell (instrument, 0).getY() + 4 }, 1, theme::outline);

        for (int step = 0; step < Pattern::stepsPerBar; ++step)
        {
            const auto cell = getCell (instrument, step).reduced (1);
            const auto velocity = pattern.at (instrument, firstStep + step);
            const auto isPlaying = playingStep == firstStep + step;
            const auto colour = velocity == 0                 ? theme::cream.interpolatedWith (theme::creamShade, (step / 4) % 2 == 0 ? 0.4f : 0.65f)
                              : velocity < Pattern::normal    ? theme::greenLight
                              : velocity < Pattern::accent    ? theme::green
                                                              : theme::orange;
            pixel::fillNotched (g, cell, isPlaying && velocity > 0 ? theme::outline : isPlaying ? theme::creamShade : colour);

            if (isPlaying && velocity > 0)
            {
                g.setColour (theme::orangeLight);
                g.fillRect (cell.reduced (2));
            }
        }
    }

    pixel::drawText (g, "Clic : frappe", { 400, footerTop + 2 }, 1, theme::green);
    pixel::drawText (g, "Clic droit : force", { 400, footerTop + 13 }, 1, theme::green);

    for (const auto& [x, colour] : { std::pair { 530, theme::greenLight }, { 546, theme::green }, { 562, theme::orange } })
        pixel::fillNotched (g, { x, footerTop + 11, 13, 11 }, colour);
}

void GroovePanel::resized()
{
    close.setBounds (width - 34, 5, 25, 25);
    previousPreset.setBounds (202, 5, 26, 25);
    nextPreset.setBounds (366, 5, 26, 25);

    auto x = 10;
    const auto place = [&] (PixelButton& button, int buttonWidth, int gap)
    {
        button.setBounds (x, footerTop, buttonWidth, 24);
        x += buttonWidth + gap;
    };

    for (auto& button : barButtons)
        place (*button, 24, 2);

    x += 8;
    place (removeBar, 24, 2);
    place (addBar, 24, 12);
    place (clear, 60, 4);
    place (undo, 72, 0);
}

} // namespace ks
