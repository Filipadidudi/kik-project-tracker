#include "ui/PluginEditor.h"

#include "export/MidiExport.h"
#include "library/SampleFile.h"
#include "ui/Theme.h"

#include <cmath>

namespace ks
{

namespace
{
    constexpr float clickVelocity = 0.8f;
    constexpr double messageSeconds = 2.0;
    constexpr int topBarHeight = 47, bottomBarHeight = 57;

    juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (p),
      pluginProcessor (p),
      card (p),
      groovePanel (p),
      mixPanel (p),
      masterAttachment (p.getParameters(), ParamIDs::masterGain, masterSlider),
      vblank (this, [this] (double now) { updateFrame (now); })
{
    setOpaque (true);
    addAndMakeVisible (stage);

    for (auto* child : std::initializer_list<juce::Component*> { &previousRoom, &nextRoom, &masterSlider, &gear, &studio,
                                                                 &playButton, &newKit, &groove, &match, &mix, &midi })
        stage.addAndMakeVisible (child);

    for (auto* child : std::initializer_list<juce::Component*> { &card, &settings, &groovePanel, &mixPanel, &toast })
        stage.addChildComponent (child);

    toast.setInterceptsMouseClicks (false, false);

    previousRoom.setTitle (utf8 ("D\xc3\xa9" "cor pr\xc3\xa9" "c\xc3\xa9" "dent"));
    nextRoom.setTitle (utf8 ("D\xc3\xa9" "cor suivant"));
    previousRoom.onClick = [this] { changeRoom (-1); };
    nextRoom.onClick = [this] { changeRoom (1); };
    gear.setTitle (utf8 ("R\xc3\xa9glages"));
    gear.onClick = [this] { showSettings (! settings.isVisible()); };

    masterSlider.setTitle ("Volume");
    masterSlider.onValueChange = [this]
    {
        if (masterSlider.isMouseButtonDown())
            showMessage ("Volume " + juce::String (masterSlider.getValue(), 1) + " dB");
    };

    // Functions of later phases: visible where they will be, but switched off.
    const auto switchOff = [this] (PixelButton& button, const juce::String& name, const juce::String& arrival)
    {
        button.setTitle (name + " (" + arrival + ")");
        button.setSwitchedOff (true);
        button.onClick = [this, text = name + " : " + arrival] { showMessage (text); };
    };

    switchOff (newKit, "New Kit", "phase 2");
    switchOff (match, "Match", "phase 4");

    playButton.setTitle ("Lecture");
    playButton.onClick = [this]
    {
        if (pluginProcessor.isSequencerRunning())
            pluginProcessor.stopSequencer();
        else
            pluginProcessor.startSequencer();

        pluginProcessor.markProjectChanged();
    };
    groove.onClick = [this] { showGroove (! groovePanel.isVisible()); };
    mix.onClick = [this] { showMix (! mixPanel.isVisible()); };
    midi.setTitle ("Glisser le groove en MIDI");
    midi.onClick = [this] { showMessage ("Glisse ce bouton sur une piste MIDI de Live"); };
    midi.onDrag = [this] { dragMidi(); };

    studio.onHit = [this] (int note)
    {
        play (note);
        showCard (note);
    };
    studio.onBackgroundClick = [this] { showCard (-1); };

    card.onClose = [this] { showCard (-1); };
    card.onAudition = [this] (int note) { play (note); };
    card.onMessage = [this] (const juce::String& text) { showMessage (text); };
    card.onChooseFile = [this] (Instrument instrument) { chooseFile (instrument); };
    settings.onClose = [this] { showSettings (false); };
    settings.onAudition = [this] (int note) { play (note); };
    groovePanel.onClose = [this] { showGroove (false); };
    groovePanel.onAudition = [this] (int note) { play (note); };
    groovePanel.onMessage = [this] (const juce::String& text) { showMessage (text); };
    mixPanel.onClose = [this] { showMix (false); };
    mixPanel.onAudition = [this] (int note) { play (note); };
    mixPanel.onMessage = [this] (const juce::String& text) { showMessage (text); };

    studio.setRoom (pluginProcessor.getStudioRoom());
    stage.roomName = studio.getRoom().name;

    // Hits queued while no interface was open are stale.
    for (HitEvent stale; pluginProcessor.popHit (stale);) {}

    // Read before setResizeLimits(), which may resize and overwrite it.
    const auto size = pluginProcessor.getEditorSize();
    setResizable (true, true);
    setResizeLimits (minWidth, minHeight, maxWidth, maxHeight);
    resizableCorner->setLookAndFeel (&cornerLook);
    setSize (juce::jlimit (minWidth, maxWidth, size.x), juce::jlimit (minHeight, maxHeight, size.y));
    updateFrame (0.0);
}

PluginEditor::~PluginEditor()
{
    if (resizableCorner != nullptr)
        resizableCorner->setLookAndFeel (nullptr);
}

void PluginEditor::play (int note)
{
    pluginProcessor.auditionNote (note, clickVelocity);
}

void PluginEditor::showPage (juce::Component& page, bool shouldShow)
{
    // One thing at a time over the studio.
    for (auto* other : std::initializer_list<juce::Component*> { &card, &settings, &groovePanel, &mixPanel })
        other->setVisible (shouldShow && other == &page);

    studio.setSelectedNote (card.isVisible() ? card.getNote() : -1);
    groove.setToggleState (groovePanel.isVisible(), juce::dontSendNotification);
    mix.setToggleState (mixPanel.isVisible(), juce::dontSendNotification);
}

void PluginEditor::showCard (int note)
{
    if (note >= 0)
        card.showNote (note);

    showPage (card, note >= 0);
}

void PluginEditor::showSettings (bool shouldShow) { showPage (settings, shouldShow); }
void PluginEditor::showGroove (bool shouldShow)   { showPage (groovePanel, shouldShow); }
void PluginEditor::showMix (bool shouldShow)      { showPage (mixPanel, shouldShow); }

//==============================================================================
void PluginEditor::chooseFile (Instrument instrument)
{
    const auto current = pluginProcessor.getSamples().get (instrument)->file.getParentDirectory();
    const auto start = current.isDirectory() && current != juce::File() ? current : juce::File::getSpecialLocation (juce::File::userMusicDirectory);

    fileChooser = std::make_unique<juce::FileChooser> ("Choisir un son", start, SampleFile::getWildcard());
    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, instrument] (const juce::FileChooser& chooser)
    {
        if (const auto file = chooser.getResult(); file != juce::File())
        {
            pluginProcessor.getSamples().load (instrument, file);
            pluginProcessor.markProjectChanged();
        }
    });
}

void PluginEditor::dragMidi()
{
    const auto pattern = pluginProcessor.getPattern();

    if (pattern.isEmpty())
    {
        showMessage ("Le groove est vide");
        return;
    }

    const auto file = writeTemporaryMidiFile (pattern);

    if (file == juce::File())
    {
        showMessage (utf8 ("Impossible de pr\xc3\xa9parer le fichier MIDI"));
        return;
    }

    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, &midi,
                                                                [safeThis = juce::Component::SafePointer<PluginEditor> (this)]
    {
        if (safeThis == nullptr)
            return;

        // Otherwise the clip and the groove would both play.
        safeThis->pluginProcessor.stopSequencer();
        safeThis->showMessage (utf8 ("MIDI gliss\xc3\xa9 : Play est coup\xc3\xa9 pour ne pas doubler"));
    });
}

int PluginEditor::findDropNote (juce::Point<int> position) const
{
    const auto isOver = [&] (const juce::Component& component)
    {
        return component.isVisible() && component.getLocalBounds().contains (component.getLocalPoint (this, position));
    };

    if (isOver (card))
        return card.getNote();

    if (isOver (groovePanel))
    {
        const auto row = groovePanel.getInstrumentAt (groovePanel.getLocalPoint (this, position));
        return row ? getInfo (*row).mainNote : -1;
    }

    if (isOver (settings) || isOver (mixPanel))
        return -1;

    return isOver (studio) ? studio.getNoteAt (studio.getLocalPoint (this, position)) : -1;
}

bool PluginEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    return std::any_of (files.begin(), files.end(), [] (const auto& path) { return SampleFile::isSupported (juce::File (path)); });
}

void PluginEditor::fileDragMove (const juce::StringArray&, int x, int y)
{
    const auto note = findDropNote ({ x, y });
    studio.setHoveredNote (note);
    const auto target = targetForNote (note);
    showMessage (target ? juce::String ("Remplacer : ") + getInfo (target->instrument).label : utf8 ("D\xc3\xa9pose le son sur un instrument"));
}

void PluginEditor::fileDragExit (const juce::StringArray&)
{
    studio.setHoveredNote (-1);
}

void PluginEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    studio.setHoveredNote (-1);
    const auto target = targetForNote (findDropNote ({ x, y }));
    const auto file = std::find_if (files.begin(), files.end(), [] (const auto& path) { return SampleFile::isSupported (juce::File (path)); });

    if (! target || file == files.end())
        return;

    pluginProcessor.getSamples().load (target->instrument, juce::File (*file));
    pluginProcessor.markProjectChanged();

    if (! groovePanel.isVisible())
        showCard (getInfo (target->instrument).mainNote);
}

//==============================================================================
void PluginEditor::changeRoom (int step)
{
    const auto& rooms = studio.getScene().rooms;
    const auto count = static_cast<int> (rooms.size());
    int current = 0;

    while (rooms[static_cast<std::size_t> (current)].id != studio.getRoom().id)
        ++current;

    studio.setRoom (rooms[static_cast<std::size_t> (((current + step) % count + count) % count)].id);
    pluginProcessor.setStudioRoom (studio.getRoom().id);
    stage.roomName = studio.getRoom().name;
    stage.repaint();
}

void PluginEditor::showMessage (const juce::String& text)
{
    toast.text = text;
    toastEnd = lastFrameTime + messageSeconds;

    const auto area = studio.getBounds();
    toast.setBounds (area.withSizeKeepingCentre (pixel::getTextWidth (text, 1) + 20, 21).withY (area.getBottom() - 29));
    toast.setVisible (true);
    toast.repaint();
}

void PluginEditor::setPixelDensity (int density)
{
    pixelDensity = density;
    resized();
}

float PluginEditor::findScale() const
{
    auto density = pixelDensity;

    if (density == 0)
    {
        const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds());
        density = display != nullptr ? juce::jmax (1, juce::roundToInt (display->scale)) : 1;
    }

    const auto fit = juce::jmin (static_cast<float> (getWidth()) / canvasWidth, static_cast<float> (getHeight()) / canvasHeight);
    return juce::jmax (1.0f, std::floor (fit * static_cast<float> (density) + 0.001f) / static_cast<float> (density));
}

void PluginEditor::updateFrame (double nowSeconds)
{
    lastFrameTime = nowSeconds;

    // The window may have moved to a display with another pixel density.
    if (! juce::approximatelyEqual (findScale(), scale))
        resized();

    for (HitEvent hit; pluginProcessor.popHit (hit);)
        studio.hit (hit.note, hit.velocity, nowSeconds * 1000.0);

    studio.updateFrame (nowSeconds * 1000.0);

    if (settings.isVisible())     settings.update (pluginProcessor.getStatus());
    if (groovePanel.isVisible())  groovePanel.update();
    if (card.isVisible())         card.update();

    if (const auto isRunning = pluginProcessor.isSequencerRunning(); isRunning != playButton.getToggleState())
    {
        playButton.setToggleState (isRunning, juce::dontSendNotification);
        playButton.setIcon (isRunning ? pixel::Icon::stop : pixel::Icon::play);
    }

    if (juce::String text; pluginProcessor.getSamples().popMessage (text))
        showMessage (text);

    pluginProcessor.collectGarbage();

    if (toast.isVisible() && nowSeconds >= toastEnd)
        toast.setVisible (false);
}

juce::Rectangle<int> PluginEditor::getStudioArea (juce::Rectangle<int> canvas)
{
    return canvas.withTrimmedTop (topBarHeight).withTrimmedBottom (bottomBarHeight).withTrimmedLeft (8).withTrimmedRight (7);
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::outline);
}

void PluginEditor::resized()
{
    pluginProcessor.setEditorSize (getWidth(), getHeight());

    scale = findScale();
    const auto width = static_cast<int> (static_cast<float> (getWidth()) / scale);
    const auto height = static_cast<int> (static_cast<float> (getHeight()) / scale);
    stage.setTransform (juce::AffineTransform::scale (scale));
    stage.setBounds (0, 0, width, height);

    // Positions measured on the 640 x 418 mock-ups.
    const auto extra = width - canvasWidth;
    const auto selectorX = 158 + extra / 2;
    previousRoom.setBounds (selectorX, 8, 28, 32);
    stage.nameArea = { selectorX + 32, 8, 224, 32 };
    nextRoom.setBounds (selectorX + 260, 8, 28, 32);
    stage.speakerArea = { 464 + extra, 15, 18, 12 };
    masterSlider.setBounds (487 + extra, 11, 72, 21);
    gear.setBounds (576 + extra, 8, 52, 32);

    const auto studioArea = getStudioArea (stage.getLocalBounds());
    studio.setBounds (studioArea);
    card.setBounds (studioArea.getRight() - 8 - InstrumentCard::width, studioArea.getY() + (studioArea.getHeight() - InstrumentCard::height) / 2,
                    InstrumentCard::width, InstrumentCard::height);
    settings.setBounds (studioArea.withSizeKeepingCentre (SettingsPanel::width, SettingsPanel::height));
    groovePanel.setBounds (studioArea.withSizeKeepingCentre (GroovePanel::width, GroovePanel::height));
    mixPanel.setBounds (studioArea.withSizeKeepingCentre (MixPanel::width, MixPanel::height));

    const auto placeButton = [&] (PixelButton& button, int left, int right)
    {
        const auto x = left * width / canvasWidth;
        button.setBounds (x, height - 47, right * width / canvasWidth - x, 38);
    };

    placeButton (playButton, 10, 61);
    placeButton (newKit, 68, 201);
    placeButton (groove, 207, 326);
    placeButton (match, 332, 437);
    placeButton (mix, 443, 525);
    placeButton (midi, 531, 630);
}

void PluginEditor::Stage::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds();
    g.fillAll (theme::outline);
    g.setColour (theme::background);
    g.fillRect (area.reduced (3));

    // Logo, with a hard shadow.
    for (const auto shadow : { true, false })
    {
        const auto offset = shadow ? 1 : 0;
        pixel::drawText (g, "KIK", { 11 + offset, 11 + offset }, 3, shadow ? theme::outline : theme::orange);
        pixel::drawText (g, "SNARE", { 65 + offset, 11 + offset }, 3, shadow ? theme::outline : theme::cream);
    }

    pixel::fillNotched (g, nameArea, theme::outline);
    const auto face = nameArea.reduced (2).withTrimmedBottom (3);
    g.setColour (theme::cream);
    g.fillRect (face);
    g.setColour (theme::creamShade);
    g.fillRect (face.withTop (face.getBottom() - 3));
    pixel::drawCentredText (g, pixel::shortenToFit (roomName, 2, face.getWidth()), face.withTrimmedBottom (2), 2, theme::outline);
    pixel::drawIcon (g, pixel::Icon::speaker, speakerArea.getPosition(), theme::cream);

    const auto studioArea = getStudioArea (area);
    g.setColour (theme::outline);
    g.fillRect (area.reduced (6, 0).withY (42).withHeight (2));
    g.fillRect (studioArea.expanded (2));
    g.setColour (theme::green);
    g.fillRect (area.reduced (7, 0).withY (studioArea.getBottom() + 4).withHeight (1));
}

void PluginEditor::CornerLook::drawCornerResizer (juce::Graphics& g, int width, int height, bool isMouseOver, bool isMouseDragging)
{
    g.setColour (isMouseOver || isMouseDragging ? theme::cream : theme::greenLight);

    for (const auto& dot : { juce::Point<int> (1, 1), { 2, 1 }, { 1, 2 } })
        g.fillRect (width - 2 - dot.x * 4, height - 2 - dot.y * 4, 3, 3);
}

void PluginEditor::Toast::paint (juce::Graphics& g)
{
    pixel::fillNotched (g, getLocalBounds(), theme::outline);
    g.setColour (theme::cream);
    g.fillRect (getLocalBounds().reduced (2));
    pixel::drawCentredText (g, text, getLocalBounds(), 1, theme::outline);
}

} // namespace ks
