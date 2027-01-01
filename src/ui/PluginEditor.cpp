#include "ui/PluginEditor.h"

#include "ui/Theme.h"

namespace ks
{

namespace
{
    constexpr float clickVelocity = 0.8f;

    juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }

    void setUpLabel (juce::Label& label, const juce::String& text, float size, int style, juce::Colour colour)
    {
        label.setText (text, juce::dontSendNotification);
        label.setFont (juce::FontOptions (size, style));
        label.setColour (juce::Label::textColourId, colour);
        label.setInterceptsMouseClicks (false, false);
    }
}

PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (p),
      pluginProcessor (p),
      masterAttachment (p.getParameters(), ParamIDs::masterGain, masterSlider),
      vblank (this, [this] (double now) { updateFrame (now); })
{
    setUpLabel (title, "KIK SNARE", 28.0f, juce::Font::bold, theme::accent);
    setUpLabel (subtitle, utf8 ("v" KS_VERSION_STRING " \xc2\xb7 sons provisoires"),
                14.0f, juce::Font::plain, theme::textDim);
    setUpLabel (statusLine, {}, 14.0f, juce::Font::plain, theme::text);
    setUpLabel (masterLabel, "Master", 14.0f, juce::Font::plain, theme::textDim);
    masterLabel.setJustificationType (juce::Justification::centredRight);

    masterSlider.setColour (juce::Slider::thumbColourId, theme::accent);
    masterSlider.setColour (juce::Slider::trackColourId, theme::outline);
    masterSlider.setColour (juce::Slider::backgroundColourId, theme::panel);
    masterSlider.setColour (juce::Slider::textBoxTextColourId, theme::text);
    masterSlider.setColour (juce::Slider::textBoxOutlineColourId, theme::outline);
    masterSlider.setTextValueSuffix (" dB");
    masterSlider.setTitle ("Master");

    for (auto* child : std::initializer_list<juce::Component*> { &title, &subtitle, &statusLine, &masterLabel, &masterSlider, &roomSelector, &studio })
        addAndMakeVisible (child);

    for (std::size_t i = 0; i < pads.size(); ++i)
    {
        pads[i] = std::make_unique<PadComponent> (instrumentAt (i));
        pads[i]->onHit = [this] (Instrument instrument) { pluginProcessor.auditionNote (getInfo (instrument).mainNote, clickVelocity); };
        pads[i]->setRepaintsOnMouseActivity (true);
        addAndMakeVisible (*pads[i]);
    }

    studio.onHit = [this] (int note) { pluginProcessor.auditionNote (note, clickVelocity); };

    const auto& rooms = studio.getScene().rooms;
    const auto currentRoom = studio.setRoom (pluginProcessor.getStudioRoom());

    for (int i = 0; i < static_cast<int> (rooms.size()); ++i)
    {
        roomSelector.addItem (rooms[static_cast<std::size_t> (i)].name, i + 1);

        if (rooms[static_cast<std::size_t> (i)].id == currentRoom)
            roomSelector.setSelectedId (i + 1, juce::dontSendNotification);
    }

    roomSelector.setTitle (utf8 ("D\xc3\xa9"  "cor"));
    roomSelector.setColour (juce::ComboBox::backgroundColourId, theme::panel);
    roomSelector.setColour (juce::ComboBox::outlineColourId, theme::outline);
    roomSelector.setColour (juce::ComboBox::textColourId, theme::text);
    roomSelector.setColour (juce::ComboBox::arrowColourId, theme::accent);
    roomSelector.onChange = [this]
    {
        const auto& chosen = studio.getScene().rooms[static_cast<std::size_t> (roomSelector.getSelectedItemIndex())];
        pluginProcessor.setStudioRoom (studio.setRoom (chosen.id));
    };

    // Hits queued while no interface was open are stale.
    for (HitEvent stale; pluginProcessor.popHit (stale);) {}

    // Read before setResizeLimits(), which may resize and overwrite it.
    const auto size = pluginProcessor.getEditorSize();
    setResizable (true, true);
    setResizeLimits (minWidth, minHeight, maxWidth, maxHeight);
    setSize (juce::jlimit (minWidth, maxWidth, size.x), juce::jlimit (minHeight, maxHeight, size.y));
    updateFrame (0.0);
}

void PluginEditor::updateFrame (double nowSeconds)
{
    const auto elapsedSeconds = lastFrameTime > 0.0 ? nowSeconds - lastFrameTime : 0.0;
    lastFrameTime = nowSeconds;

    for (auto& pad : pads)
        pad->advance (elapsedSeconds);

    for (HitEvent hit; pluginProcessor.popHit (hit);)
    {
        pads[indexOf (hit.instrument)]->flash (hit.velocity);
        studio.hit (hit.note, hit.velocity, nowSeconds * 1000.0);
    }

    studio.updateFrame (nowSeconds * 1000.0);

    statusLine.setText (describeStatus(), juce::dontSendNotification);
}

juce::String PluginEditor::describeStatus() const
{
    const auto& status = pluginProcessor.getStatus();
    const auto separator = utf8 ("  \xc2\xb7  ");
    juce::String text;

    if (status.hostProvidesTempo.load())
        text << juce::String (status.bpm.load(), 2) << " BPM" << separator
             << (status.isPlaying.load() ? "Lecture" : utf8 ("Arr\xc3\xaat")) << separator
             << "Temps " << juce::String (status.ppqPosition.load(), 1);
    else
        text << "Pas de tempo fourni par le DAW";

    text << separator << juce::String (status.sampleRate.load() / 1000.0, 1) << " kHz"
         << separator << status.blockSize.load() << " samples"
         << separator << status.activeVoices.load() << " voix";

    return text;
}

void PluginEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::background);
}

void PluginEditor::resized()
{
    pluginProcessor.setEditorSize (getWidth(), getHeight());

    auto area = getLocalBounds().reduced (16);

    auto header = area.removeFromTop (40);
    auto master = header.removeFromRight (juce::jmin (280, header.getWidth() / 3));
    masterLabel.setBounds (master.removeFromLeft (60));
    masterSlider.setBounds (master);
    roomSelector.setBounds (header.removeFromRight (170).reduced (0, 6));
    title.setBounds (header.removeFromLeft (172));
    subtitle.setBounds (header);

    statusLine.setBounds (area.removeFromBottom (24));
    area.removeFromBottom (4);

    // 13 pads on two rows: 7 + 6. The studio takes everything that is left.
    constexpr int gap = 6;
    constexpr std::array<int, 2> padsPerRow { 7, 6 };
    const auto rowHeight = juce::jlimit (44, 80, area.getHeight() / 10);
    auto padArea = area.removeFromBottom (2 * rowHeight + gap);
    std::size_t next = 0;

    for (const auto count : padsPerRow)
    {
        auto row = padArea.removeFromTop (rowHeight);
        padArea.removeFromTop (gap);

        for (int i = count; i > 0; --i)
        {
            pads[next++]->setBounds (row.removeFromLeft ((row.getWidth() - (i - 1) * gap) / i));
            row.removeFromLeft (gap);
        }
    }

    studio.setBounds (area.withTrimmedTop (8).withTrimmedBottom (10));
}

} // namespace ks
