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
        const juce::Identifier sequencer { "SEQUENCER" };
        const juce::Identifier on { "on" };
    }

    constexpr float minGainDb = -60.0f;

    std::unique_ptr<juce::AudioProcessorParameterGroup> createChannelParameters (Instrument instrument)
    {
        using Channel = ParamIDs::Channel;
        const auto& info = getInfo (instrument);
        // Audio Units sort by this number: raise it for parameters added later.
        const auto id = [&] (Channel c) { return juce::ParameterID { ParamIDs::forChannel (instrument, c), 2 }; };
        const auto name = [&] (const char* what) { return juce::String (info.label) + " " + what; };

        auto group = std::make_unique<juce::AudioProcessorParameterGroup> (info.id, info.label, "|");

        group->addChild (std::make_unique<juce::AudioParameterFloat> (
            id (Channel::volume), name ("Volume"), juce::NormalisableRange<float> { minGainDb, 6.0f, 0.1f, 2.5f }, 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));

        group->addChild (std::make_unique<juce::AudioParameterFloat> (
            id (Channel::pan), name ("Pan"), juce::NormalisableRange<float> { -50.0f, 50.0f, 1.0f }, 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float value, int)
            {
                const auto amount = juce::roundToInt (value);
                return amount == 0 ? juce::String ("C") : juce::String (std::abs (amount)) + (amount < 0 ? "L" : "R");
            })));

        group->addChild (std::make_unique<juce::AudioParameterFloat> (
            id (Channel::pitch), name ("Pitch"), juce::NormalisableRange<float> { -24.0f, 24.0f, 0.1f }, 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("st")));

        group->addChild (std::make_unique<juce::AudioParameterBool> (id (Channel::mute), name ("Mute"), false));
        group->addChild (std::make_unique<juce::AudioParameterBool> (id (Channel::solo), name ("Solo"), false));
        group->addChild (std::make_unique<juce::AudioParameterBool> (
            id (Channel::direct), name ("Direct Out"), false, juce::AudioParameterBoolAttributes().withAutomatable (false)));

        return group;
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        juce::AudioProcessorValueTreeState::ParameterLayout layout;

        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { ParamIDs::masterGain, 1 },
            "Master",
            juce::NormalisableRange<float> { minGainDb, 6.0f, 0.1f, 2.5f },
            0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("dB")));

        for (std::size_t i = 0; i < numInstruments; ++i)
            layout.add (createChannelParameters (instrumentAt (i)));

        return layout;
    }
}

juce::String ParamIDs::forChannel (Instrument instrument, Channel parameter)
{
    constexpr std::array suffixes { "_volume", "_pan", "_pitch", "_mute", "_solo", "_direct" };
    return juce::String (getInfo (instrument).id) + suffixes[static_cast<std::size_t> (parameter)];
}

juce::AudioProcessor::BusesProperties PluginProcessor::createBuses()
{
    auto buses = BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);

    for (std::size_t i = 0; i < numInstruments; ++i)
        buses.addBus (false, getInfo (instrumentAt (i)).label, juce::AudioChannelSet::stereo(), false);

    return buses;
}

PluginProcessor::PluginProcessor() : PluginProcessor (createPlaceholderKit()) {}

PluginProcessor::PluginProcessor (Kit builtInKit)
    : AudioProcessor (createBuses()),
      engine (builtInKit),
      samples (engine, builtInKit),
      parameters (*this, nullptr, StateIDs::parameters, createParameterLayout()),
      masterGainDb (parameters.getRawParameterValue (ParamIDs::masterGain))
{
    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto find = [&] (ParamIDs::Channel c) { return parameters.getRawParameterValue (ParamIDs::forChannel (instrumentAt (i), c)); };
        using C = ParamIDs::Channel;
        channelParameters[i] = { find (C::volume), find (C::pan), find (C::pitch), find (C::mute), find (C::solo), find (C::direct) };
    }

    setPattern (Pattern::getPresets().front());
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    if (layout.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return std::all_of (layout.outputBuses.begin(), layout.outputBuses.end(), [] (const auto& bus)
    {
        return bus.isDisabled() || bus == juce::AudioChannelSet::stereo();
    });
}

void PluginProcessor::prepareToPlay (double sampleRate, int maximumBlockSize)
{
    engine.prepare (sampleRate);
    updateChannels();
    clock.stop();
    hostWasPlaying = false;
    masterGain.reset (sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterGainDb->load(), minGainDb));

    status.sampleRate.store (sampleRate, std::memory_order_relaxed);
    status.blockSize.store (maximumBlockSize, std::memory_order_relaxed);
}

double PluginProcessor::getTailLengthSeconds() const
{
    double longest = 0.0;

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto sample = samples.get (instrumentAt (i));
        longest = juce::jmax (longest, sample->audio.getNumSamples() / sample->sampleRate);
    }

    // The lowest pitch plays four times slower, and the lowest tom a little more.
    return longest * 6.0;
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

    updateChannels();
    updateSequencer (numSamples);

    for (AuditionEvent event; notesFromUi.pop (event);)
        playNote (event.note, event.velocity);

    // Render up to each event so hits land on their exact sample.
    const auto outputs = findOutputs (buffer);
    int rendered = 0;
    int step = 0;

    const auto renderUntil = [&] (int position)
    {
        engine.render (outputs, rendered, position - rendered);
        rendered = position;
    };

    const auto playStepsUntil = [&] (int position)
    {
        for (; step < clock.getNumSteps() && clock.getStep (step).offset <= position; ++step)
        {
            renderUntil (clock.getStep (step).offset);
            playStep (clock.getStep (step));
        }
    };

    for (const auto metadata : midi)
    {
        const auto position = juce::jlimit (rendered, numSamples, metadata.samplePosition);
        playStepsUntil (position);
        renderUntil (position);
        handleMidi (metadata);
    }

    playStepsUntil (numSamples);
    renderUntil (numSamples);
    engine.endBlock();

    // The separate outputs are mixed in the DAW: the master only drives Main.
    auto mainOutput = getBusBuffer (buffer, false, 0);
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (masterGainDb->load (std::memory_order_relaxed), minGainDb));
    masterGain.applyGain (mainOutput, numSamples);

    status.activeVoices.store (engine.getNumActiveVoices(), std::memory_order_relaxed);
}

void PluginProcessor::updateChannels() noexcept
{
    constexpr auto relaxed = std::memory_order_relaxed;
    const auto isOn = [] (const std::atomic<float>* value) { return value->load (relaxed) > 0.5f; };
    const auto anySolo = std::any_of (channelParameters.begin(), channelParameters.end(), [&] (const auto& c) { return isOn (c.solo); });

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto& channel = channelParameters[i];
        const auto isSilent = isOn (channel.mute) || (anySolo && ! isOn (channel.solo));
        const auto gain = isSilent ? 0.0f : juce::Decibels::decibelsToGain (channel.volume->load (relaxed), minGainDb);

        // Balance: the centre is the untouched sound, each side only lowers the other.
        const auto pan = channel.pan->load (relaxed) / 50.0f;
        engine.setChannel (instrumentAt (i), gain * juce::jmin (1.0f, 1.0f - pan), gain * juce::jmin (1.0f, 1.0f + pan),
                           channel.pitch->load (relaxed));
    }
}

DrumEngine::Outputs PluginProcessor::findOutputs (juce::AudioBuffer<float>& buffer) const noexcept
{
    DrumEngine::Outputs outputs;
    outputs.fill ({ buffer.getWritePointer (0), buffer.getWritePointer (1) });

    for (std::size_t i = 0; i < numInstruments; ++i)
    {
        const auto* bus = getBus (false, static_cast<int> (i) + 1);

        // Not connected by the DAW: stay in Main rather than vanish.
        if (bus == nullptr || ! bus->isEnabled() || channelParameters[i].direct->load (std::memory_order_relaxed) < 0.5f)
            continue;

        const auto left = bus->getChannelIndexInProcessBlockBuffer (0);
        const auto right = bus->getChannelIndexInProcessBlockBuffer (1);

        if (left >= 0 && right >= 0 && juce::jmax (left, right) < buffer.getNumChannels())
            outputs[i] = { buffer.getWritePointer (left), buffer.getWritePointer (right) };
    }

    return outputs;
}

//==============================================================================
void PluginProcessor::updateSequencer (int numSamples) noexcept
{
    constexpr auto relaxed = std::memory_order_relaxed;
    constexpr double defaultBpm = 92.0;

    std::optional<double> hostPosition;
    std::optional<StepClock::Loop> loop;
    auto bpm = defaultBpm;
    bool hasTempo = false, hostIsPlaying = false;

    if (auto* hostPlayHead = getPlayHead())
    {
        if (const auto position = hostPlayHead->getPosition())
        {
            if (const auto hostBpm = position->getBpm(); hostBpm && *hostBpm > 0.0)
            {
                hasTempo = true;
                bpm = *hostBpm;
            }

            if (const auto ppq = position->getPpqPosition())
                hostPosition = *ppq;

            if (const auto points = position->getLoopPoints(); points && position->getIsLooping())
                loop = StepClock::Loop { points->ppqStart, points->ppqEnd };

            hostIsPlaying = position->getIsPlaying();
        }
    }

    // Stop in the DAW stops everything; Play in the DAW starts it again in sync.
    if (hostIsPlaying || hostWasPlaying)
        playsWithoutHost.store (false, relaxed);

    hostWasPlaying = hostIsPlaying;
    const auto plays = sequencerOn.load (relaxed) && (hostIsPlaying || playsWithoutHost.load (relaxed));
    const auto followsHost = hostIsPlaying && hostPosition.has_value();

    if (! plays)
    {
        clock.stop();
        clock.process (0.0, 0.0, 0.0, 0, {}); // No steps in this block.
        freePosition = 0.0;
        status.currentStep.store (-1, relaxed);
    }
    else
    {
        clock.process (followsHost ? *hostPosition : freePosition, bpm, status.sampleRate.load (relaxed), numSamples,
                       followsHost ? loop : std::nullopt);
        freePosition = followsHost ? 0.0 : clock.getEndPosition();
    }

    status.hostProvidesTempo.store (hasTempo, relaxed);
    status.bpm.store (bpm, relaxed);
    status.isPlaying.store (hostIsPlaying, relaxed);
    status.ppqPosition.store (hostPosition.value_or (0.0), relaxed);
}

void PluginProcessor::playStep (const StepClock::Step& step) noexcept
{
    const auto length = livePattern.getNumSteps();
    const auto index = static_cast<int> (((step.index % length) + length) % length);
    status.currentStep.store (index, std::memory_order_relaxed);

    for (std::size_t i = 0; i < numInstruments; ++i)
        if (const auto velocity = livePattern.getVelocity (instrumentAt (i), index); velocity > 0)
            playNote (getInfo (instrumentAt (i)).mainNote, static_cast<float> (velocity) / 127.0f);
}

void PluginProcessor::startSequencer() noexcept
{
    playsWithoutHost.store (! status.isPlaying.load());
    sequencerOn.store (true);
}

void PluginProcessor::stopSequencer() noexcept
{
    sequencerOn.store (false);
    playsWithoutHost.store (false);
}

bool PluginProcessor::isSequencerRunning() const noexcept
{
    return sequencerOn.load() && (status.isPlaying.load() || playsWithoutHost.load());
}

Pattern PluginProcessor::getPattern() const
{
    const juce::ScopedLock lock (uiStateLock);
    return pattern;
}

void PluginProcessor::setPattern (const Pattern& newPattern)
{
    const juce::ScopedLock lock (uiStateLock);
    pattern = newPattern;
    livePattern.set (newPattern);
}

void PluginProcessor::markProjectChanged()
{
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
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

void PluginProcessor::auditionNote (int midiNote, float velocity) noexcept
{
    notesFromUi.push ({ midiNote, velocity });
}

juce::String PluginProcessor::getStudioRoom() const
{
    const juce::ScopedLock lock (uiStateLock);
    return studioRoom;
}

void PluginProcessor::setStudioRoom (const juce::String& id)
{
    const juce::ScopedLock lock (uiStateLock);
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

    root.appendChild (samples.toValueTree(), nullptr);

    juce::ValueTree sequencer (StateIDs::sequencer);
    sequencer.setProperty (StateIDs::on, sequencerOn.load(), nullptr);
    sequencer.appendChild (getPattern().toValueTree(), nullptr);
    root.appendChild (sequencer, nullptr);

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

    if (auto saved = root.getChildWithName (StateIDs::parameters).createCopy(); saved.isValid())
    {
        // JUCE leaves a parameter that is absent from the file at its current
        // value; a project saved by an older version means the default one.
        for (auto* parameter : AudioProcessor::getParameters())
        {
            const auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter);

            if (ranged != nullptr && ! saved.getChildWithProperty ("id", ranged->paramID).isValid())
                saved.appendChild (juce::ValueTree { "PARAM", { { "id", ranged->paramID }, { "value", ranged->convertFrom0to1 (ranged->getDefaultValue()) } } }, nullptr);
        }

        parameters.replaceState (saved);
    }

    if (const auto editor = root.getChildWithName (StateIDs::editor); editor.isValid())
    {
        setEditorSize (editor.getProperty (StateIDs::width, defaultEditorWidth),
                       editor.getProperty (StateIDs::height, defaultEditorHeight));
        setStudioRoom (editor.getProperty (StateIDs::room).toString());
    }

    // Absent before version 2: the built-in sounds.
    samples.restore (root.getChildWithName ("KIT"));

    if (const auto sequencer = root.getChildWithName (StateIDs::sequencer); sequencer.isValid())
    {
        setPattern (Pattern::fromValueTree (sequencer.getChildWithName ("PATTERN")));
        playsWithoutHost.store (false);
        sequencerOn.store (sequencer.getProperty (StateIDs::on, false));
    }
}

} // namespace ks
