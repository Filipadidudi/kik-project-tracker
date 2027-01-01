#include "plugin/PluginProcessor.h"

#include "engine/PlaceholderKit.h"
#include "ui/PluginEditor.h"

namespace ks
{

namespace
{
    namespace StateIDs
    {
        const juce::Identifier root { "KIKSNARE" };
        const juce::Identifier schemaVersion { "schemaVersion" };
        const juce::Identifier parameters { "PARAMETERS" };
        const juce::Identifier editor { "EDITOR" };
        const juce::Identifier width { "width" };
        const juce::Identifier height { "height" };
        const juce::Identifier room { "room" };
    }

    constexpr float minGainDb = -60.0f;

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::masterGain, 1 },
            "Master",
            juce::NormalisableRange<float> { minGainDb, 6.0f, 0.1f, 2.5f },
            0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));

        return layout;
    }
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true)),
      engine (createPlaceholderKit()),
      parameters (*this, nullptr, StateIDs::parameters, createParameterLayout()),
      masterGainDb (parameters.getRawParameterValue (ParamIDs::masterGain))
{
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    return layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PluginProcessor::prepareToPlay (double sampleRate, int maximumBlockSize)
{
    engine.prepare (sampleRate);
    masterGain.reset (sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterGainDb->load(), minGainDb));

    status.sampleRate.store (sampleRate, std::memory_order_relaxed);
    status.blockSize.store (maximumBlockSize, std::memory_order_relaxed);
}

void PluginProcessor::reset()
{
    engine.reset();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    const juce::ScopedNoDenormals noDenormals;
    const auto numSamples = buffer.getNumSamples();
    buffer.clear();

    updateTransportStatus();

    for (AuditionEvent event; notesFromUi.pop (event);)
        playNote (event.note, event.velocity);

    // Render up to each event so hits land on their exact sample.
    int rendered = 0;

    for (const auto metadata : midi)
    {
        const auto position = juce::jlimit (rendered, numSamples, metadata.samplePosition);
        engine.render (buffer, rendered, position - rendered);
        rendered = position;
        handleMidi (metadata);
    }

    engine.render (buffer, rendered, numSamples - rendered);

    masterGain.setTargetValue (juce::Decibels::decibelsToGain (masterGainDb->load (std::memory_order_relaxed), minGainDb));
    masterGain.applyGain (buffer, numSamples);

    status.activeVoices.store (engine.getNumActiveVoices(), std::memory_order_relaxed);
}

void PluginProcessor::playNote (int note, float velocity) noexcept
{
    const auto target = targetForNote (note);

    if (! target)
        return;

    engine.trigger (target->instrument, velocity, target->semitones);

    // Dropped when no interface is reading: a missed flash never matters.
    hitsForUi.push ({ note, target->instrument, velocity });
}

void PluginProcessor::handleMidi (const juce::MidiMessageMetadata& metadata) noexcept
{
    // Read the raw bytes: building a MidiMessage may allocate for long SysEx.
    if (metadata.numBytes < 3)
        return;

    const auto type = metadata.data[0] & 0xf0;
    const int number = metadata.data[1];
    const int value = metadata.data[2];

    if (type == 0x90 && value > 0)
    {
        playNote (number, static_cast<float> (value) / 127.0f);
    }
    else if (type == 0xb0 && (number == 120 || number == 123))  // All sound off, all notes off
    {
        engine.stopAll();
    }
}

void PluginProcessor::updateTransportStatus() noexcept
{
    constexpr auto relaxed = std::memory_order_relaxed;
    bool hasTempo = false;

    if (auto* hostPlayHead = getPlayHead())
    {
        if (const auto position = hostPlayHead->getPosition())
        {
            if (const auto bpm = position->getBpm())
            {
                hasTempo = true;
                status.bpm.store (*bpm, relaxed);
            }

            status.isPlaying.store (position->getIsPlaying(), relaxed);
            status.ppqPosition.store (position->getPpqPosition().orFallback (0.0), relaxed);
        }
    }

    status.hostProvidesTempo.store (hasTempo, relaxed);
}

void PluginProcessor::auditionNote (int midiNote, float velocity) noexcept
{
    notesFromUi.push ({ midiNote, velocity });
}

juce::String PluginProcessor::getStudioRoom() const
{
    const juce::ScopedLock lock (roomLock);
    return studioRoom;
}

void PluginProcessor::setStudioRoom (const juce::String& id)
{
    const juce::ScopedLock lock (roomLock);
    studioRoom = id;
}

juce::Point<int> PluginProcessor::getEditorSize() const noexcept
{
    return { editorWidth.load(), editorHeight.load() };
}

void PluginProcessor::setEditorSize (int width, int height) noexcept
{
    editorWidth.store (width);
    editorHeight.store (height);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
void PluginProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    juce::ValueTree root (StateIDs::root);
    root.setProperty (StateIDs::schemaVersion, stateSchemaVersion, nullptr);
    root.appendChild (parameters.copyState(), nullptr);

    const auto size = getEditorSize();
    juce::ValueTree editor (StateIDs::editor);
    editor.setProperty (StateIDs::width, size.x, nullptr);
    editor.setProperty (StateIDs::height, size.y, nullptr);
    editor.setProperty (StateIDs::room, getStudioRoom(), nullptr);
    root.appendChild (editor, nullptr);

    if (const auto xml = root.createXml())
        copyXmlToBinary (*xml, destination);
}

void PluginProcessor::setStateInformation (const void* data, int size)
{
    const auto xml = getXmlFromBinary (data, size);

    // Unknown data: keep the current state rather than half-loading it.
    if (xml == nullptr || ! xml->hasTagName (StateIDs::root))
        return;

    const auto root = juce::ValueTree::fromXml (*xml);

    if (const auto saved = root.getChildWithName (StateIDs::parameters); saved.isValid())
        parameters.replaceState (saved.createCopy());

    if (const auto editor = root.getChildWithName (StateIDs::editor); editor.isValid())
    {
        setEditorSize (editor.getProperty (StateIDs::width, defaultEditorWidth),
                       editor.getProperty (StateIDs::height, defaultEditorHeight));
        setStudioRoom (editor.getProperty (StateIDs::room).toString());
    }
}

} // namespace ks
