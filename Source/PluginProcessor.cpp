#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"

namespace
{
constexpr int controllerCount = 128;
}

HordakRetroLabProcessor::HordakRetroLabProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()),
      snapshots ([this] { return apvts.copyState().createCopy(); },
                 // A copy, so that the live settings never share nodes with a stored slot.
                 [this] (const juce::ValueTree& state) { apvts.replaceState (state.createCopy()); })
{
    parameterCache.bind (apvts);

    parameterIds = hordak::state::parameterIdsOf (apvts);
    midiParameters.reserve (parameterIds.size());

    for (const auto& parameterId : parameterIds)
        midiParameters.push_back (apvts.getParameter (parameterId));

    for (auto& target : controllerTargets)
        target.store (-1);

    for (auto& rate : modulationRates)
        rate.store (0.0f);

    // Both snapshots start with the settings the plugin has when it is created, and A is active.
    snapshots.reset();
}

juce::AudioProcessorValueTreeState::ParameterLayout HordakRetroLabProcessor::createParameterLayout()
{
    return hordak::params::createLayout();
}

void HordakRetroLabProcessor::prepareToPlay (double newSampleRate, int newSamplesPerBlock)
{
    chain.prepare (newSampleRate, newSamplesPerBlock, 2);
    setLatencySamples (chain.getLatencySamples());
}

bool HordakRetroLabProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == output;
}

void HordakRetroLabProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    handleMidi (midi);

    hordak::dsp::SignalSettings settings;
    parameterCache.read (settings);

    // The host tempo, when the host gives one. Sync uses it; without it, Sync uses its own Tempo value.
    if (auto* hostPlayHead = getPlayHead())
        if (const auto position = hostPlayHead->getPosition())
            if (const auto bpm = position->getBpm())
                settings.hostTempoBpm = *bpm;

    chain.setSettings (settings);

    // The interface takes the tape stop's length from the host tempo, so the block publishes the tempo it sets.
    hostTempoBpm.store (static_cast<float> (settings.hostTempoBpm), std::memory_order_relaxed);

    const auto rates = chain.getModulationRates();
    modulationRates[0].store (static_cast<float> (rates.wowHz));
    modulationRates[1].store (static_cast<float> (rates.flutterHz));
    modulationRates[2].store (static_cast<float> (rates.driftHz));
    modulationRates[3].store (static_cast<float> (rates.warpHz));

    raisePeak (inputPeak, buffer.getMagnitude (0, buffer.getNumSamples()));
    chain.process (buffer);
    raisePeak (outputPeak, buffer.getMagnitude (0, buffer.getNumSamples()));
}

void HordakRetroLabProcessor::raisePeak (std::atomic<float>& peak, float value) noexcept
{
    auto current = peak.load (std::memory_order_relaxed);

    while (value > current && ! peak.compare_exchange_weak (current, value, std::memory_order_relaxed))
    {
    }
}

float HordakRetroLabProcessor::takeInputPeak() noexcept
{
    return inputPeak.exchange (0.0f, std::memory_order_relaxed);
}

float HordakRetroLabProcessor::takeOutputPeak() noexcept
{
    return outputPeak.exchange (0.0f, std::memory_order_relaxed);
}

float HordakRetroLabProcessor::getStageMeanSquare (hordak::dsp::MeteredStage stage) const noexcept
{
    return chain.getStageMeanSquare (stage);
}

float HordakRetroLabProcessor::getHostTempoBpm() const noexcept
{
    return hostTempoBpm.load (std::memory_order_relaxed);
}

float HordakRetroLabProcessor::getModulationRateHz (Modulation which) const noexcept
{
    return modulationRates[static_cast<size_t> (which)].load (std::memory_order_relaxed);
}

void HordakRetroLabProcessor::handleMidi (const juce::MidiBuffer& midi) noexcept
{
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();

        if (! message.isController())
            continue;

        const auto controller = juce::jlimit (0, controllerCount - 1, message.getControllerNumber());
        const auto learning = learningIndex.load (std::memory_order_relaxed);

        if (learning >= 0)
        {
            // The learn takes this controller message. The parameter gives up any controller it had.
            for (auto& target : controllerTargets)
                if (target.load (std::memory_order_relaxed) == learning)
                    target.store (-1, std::memory_order_relaxed);

            controllerTargets[controller].store (learning, std::memory_order_relaxed);
            learningIndex.store (-1, std::memory_order_relaxed);
        }

        const auto target = controllerTargets[controller].load (std::memory_order_relaxed);

        if (target >= 0 && target < static_cast<int> (midiParameters.size()) && midiParameters[static_cast<size_t> (target)] != nullptr)
            midiParameters[static_cast<size_t> (target)]->setValueNotifyingHost (static_cast<float> (message.getControllerValue()) / 127.0f);
    }
}

int HordakRetroLabProcessor::parameterIndexOf (const juce::String& parameterId) const
{
    for (size_t i = 0; i < parameterIds.size(); ++i)
        if (parameterIds[i] == parameterId)
            return static_cast<int> (i);

    return -1;
}

void HordakRetroLabProcessor::startMidiLearn (const juce::String& parameterId)
{
    learningIndex.store (parameterIndexOf (parameterId));
}

void HordakRetroLabProcessor::cancelMidiLearn()
{
    learningIndex.store (-1);
}

bool HordakRetroLabProcessor::isMidiLearning (const juce::String& parameterId) const
{
    const auto index = parameterIndexOf (parameterId);
    return index >= 0 && learningIndex.load() == index;
}

bool HordakRetroLabProcessor::isMidiLearning() const
{
    return learningIndex.load() >= 0;
}

int HordakRetroLabProcessor::getMidiController (const juce::String& parameterId) const
{
    const auto index = parameterIndexOf (parameterId);

    if (index < 0)
        return -1;

    for (int controller = 0; controller < controllerCount; ++controller)
        if (controllerTargets[controller].load() == index)
            return controller;

    return -1;
}

void HordakRetroLabProcessor::clearMidiAssignment (const juce::String& parameterId)
{
    const auto index = parameterIndexOf (parameterId);

    if (index < 0)
        return;

    for (auto& target : controllerTargets)
        if (target.load() == index)
            target.store (-1);
}

void HordakRetroLabProcessor::clearAllMidiAssignments()
{
    for (auto& target : controllerTargets)
        target.store (-1);
}

std::vector<hordak::state::MidiAssignment> HordakRetroLabProcessor::midiAssignments() const
{
    std::vector<hordak::state::MidiAssignment> assignments;

    for (int controller = 0; controller < controllerCount; ++controller)
    {
        const auto index = controllerTargets[controller].load();

        if (index >= 0 && index < static_cast<int> (parameterIds.size()))
            assignments.push_back ({ controller, parameterIds[static_cast<size_t> (index)] });
    }

    return assignments;
}

void HordakRetroLabProcessor::setMidiAssignments (const std::vector<hordak::state::MidiAssignment>& assignments)
{
    clearAllMidiAssignments();
    learningIndex.store (-1);

    for (const auto& assignment : assignments)
    {
        const auto index = parameterIndexOf (assignment.parameterId);

        if (index >= 0 && assignment.controller >= 0 && assignment.controller < controllerCount)
            controllerTargets[assignment.controller].store (index);
    }
}

int HordakRetroLabProcessor::getActiveSnapshot() const
{
    return snapshots.getActive();
}

void HordakRetroLabProcessor::endMorph()
{
    if (! morphing)
        return;

    // The live settings are a mix while a morph runs. The active slot still holds the settings from before the morph,
    // so they come back before anything else changes.
    morphing = false;
    apvts.replaceState (snapshots.stored (snapshots.getActive()).createCopy());
}

void HordakRetroLabProcessor::selectSnapshot (int slot)
{
    endMorph();
    snapshots.select (slot);
}

void HordakRetroLabProcessor::copySnapshot (int from, int to)
{
    endMorph();
    snapshots.copy (from, to);
}

void HordakRetroLabProcessor::morphSnapshots (float amount)
{
    if (! morphing)
    {
        // The ends of the morph are the stored settings, so the live settings are stored first and then only moved.
        snapshots.storeActive();
        morphing = true;
    }

    hordak::state::morphParameters (apvts, snapshots.stored (0), snapshots.stored (1), amount, { hordak::params::id::bypass });

    // At either end the live settings are exactly that slot, so the slot becomes the active one without a restore.
    if (amount <= 0.0f || amount >= 1.0f)
    {
        snapshots.adopt (amount <= 0.0f ? 0 : 1);
        morphing = false;
    }
}

juce::AudioProcessorEditor* HordakRetroLabProcessor::createEditor()
{
    return new HordakRetroLabEditor (*this);
}

juce::ValueTree HordakRetroLabProcessor::settledSnapshot (int slot) const
{
    // A morph in progress is not saved: while it runs, the active slot is read as it was before the morph, so the file
    // never holds a mix.
    if (morphing && slot == snapshots.getActive())
        return snapshots.stored (slot).createCopy();

    return snapshots.current (slot).createCopy();
}

void HordakRetroLabProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    hordak::state::PluginState state;
    state.parameters = settledSnapshot (snapshots.getActive());
    state.snapshots[0] = settledSnapshot (0);
    state.snapshots[1] = settledSnapshot (1);
    state.activeSnapshot = snapshots.getActive();
    state.midi = midiAssignments();

    copyXmlToBinary (*hordak::state::toXml (state), destData);
}

void HordakRetroLabProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr)
        return;

    const auto state = hordak::state::fromXml (*xml);

    if (! state.parameters.isValid())
        return;

    morphing = false;
    hordak::state::applyParameters (apvts, state.parameters);
    snapshots.load (state.activeSnapshot, state.snapshots[0], state.snapshots[1]);
    setMidiAssignments (state.midi);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HordakRetroLabProcessor();
}
