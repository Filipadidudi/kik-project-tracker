#include "ui/PluginEditor.h"

#include "ui/Theme.h"

namespace ks
{

namespace
{
    constexpr float padClickVelocity = 0.8f;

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
      vblank (this, [this] (double now)
      {
          updateFrame (lastFrameTime > 0.0 ? now - lastFrameTime : 0.0);
          lastFrameTime = now;
      })
{
    setUpLabel (title, "KIK SNARE", 28.0f, juce::Font::bold, theme::accent);
    setUpLabel (subtitle, utf8 ("v" KS_VERSION_STRING " \xc2\xb7 interface de test, sons provisoires"),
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

    for (auto* child : std::initializer_list<juce::Component*> { &title, &subtitle, &statusLine, &masterLabel, &masterSlider })
        addAndMakeVisible (child);

    for (std::size_t i = 0; i < pads.size(); ++i)
    {
        pads[i] = std::make_unique<PadComponent> (instrumentAt (i));
        pads[i]->onHit = [this] (Instrument instrument) { pluginProcessor.auditionPad (instrument, padClickVelocity); };
        pads[i]->setRepaintsOnMouseActivity (true);
        addAndMakeVisible (*pads[i]);
    }

    // Hits queued while no interface was open are stale.
    for (HitEvent stale; pluginProcessor.popHit (stale);) {}

    // Read before setResizeLimits(), which may resize and overwrite it.
    const auto size = pluginProcessor.getEditorSize();
    setResizable (true, true);
    setResizeLimits (640, 420, 1800, 1200);
    setSize (juce::jlimit (640, 1800, size.x), juce::jlimit (420, 1200, size.y));
    updateFrame (0.0);
}

void PluginEditor::updateFrame (double elapsedSeconds)
{
    for (auto& pad : pads)
        pad->advance (elapsedSeconds);

    for (HitEvent hit; pluginProcessor.popHit (hit);)
        pads[indexOf (hit.instrument)]->flash (hit.velocity);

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

    auto header = area.removeFromTop (48);
    auto master = header.removeFromRight (juce::jmin (300, header.getWidth() / 3));
    masterLabel.setBounds (master.removeFromLeft (64));
    masterSlider.setBounds (master);
    title.setBounds (header.removeFromLeft (180));
    subtitle.setBounds (header);

    statusLine.setBounds (area.removeFromBottom (28));
    area.reduce (0, 8);

    // 13 pads on 3 rows: 5 + 4 + 4.
    constexpr int gap = 8;
    constexpr std::array<int, 3> padsPerRow { 5, 4, 4 };
    const auto rowHeight = (area.getHeight() - 2 * gap) / 3;
    std::size_t next = 0;

    for (const auto count : padsPerRow)
    {
        auto row = area.removeFromTop (rowHeight);
        area.removeFromTop (gap);

        for (int i = count; i > 0; --i)
        {
            pads[next++]->setBounds (row.removeFromLeft ((row.getWidth() - (i - 1) * gap) / i));
            row.removeFromLeft (gap);
        }
    }
}

} // namespace ks
