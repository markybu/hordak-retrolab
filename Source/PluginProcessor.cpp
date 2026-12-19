#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters/ParameterLayout.h"

HordakRetroLabProcessor::HordakRetroLabProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout()),
      midiLearn (apvts),
      snapshots (apvts)
{
    parameterCache.bind (apvts);

    for (auto& rate : modulationRates)
        rate.store (0.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout HordakRetroLabProcessor::createParameterLayout()
{
    return hordak::params::createLayout();
}

void HordakRetroLabProcessor::prepareToPlay (double newSampleRate, int newSamplesPerBlock)
{
    chain.prepare (newSampleRate, newSamplesPerBlock, 2);
    outputCorrelation.prepare (newSampleRate);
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

    midiLearn.handle (midi);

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
    outputCorrelation.process (buffer, buffer.getNumSamples());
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

float HordakRetroLabProcessor::getStereoCorrelation() const noexcept
{
    return outputCorrelation.getCorrelation();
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

void HordakRetroLabProcessor::startMidiLearn (const juce::String& parameterId)
{
    midiLearn.start (parameterId);
}

void HordakRetroLabProcessor::cancelMidiLearn()
{
    midiLearn.cancel();
}

bool HordakRetroLabProcessor::isMidiLearning (const juce::String& parameterId) const
{
    return midiLearn.isLearning (parameterId);
}

bool HordakRetroLabProcessor::isMidiLearning() const
{
    return midiLearn.isLearning();
}

int HordakRetroLabProcessor::getMidiController (const juce::String& parameterId) const
{
    return midiLearn.getController (parameterId);
}

int HordakRetroLabProcessor::getMidiNote (const juce::String& parameterId) const
{
    return midiLearn.getNote (parameterId);
}

void HordakRetroLabProcessor::clearMidiAssignment (const juce::String& parameterId)
{
    midiLearn.clear (parameterId);
}

void HordakRetroLabProcessor::clearAllMidiAssignments()
{
    midiLearn.clearAll();
}

int HordakRetroLabProcessor::getActiveSnapshot() const
{
    return snapshots.getActive();
}

void HordakRetroLabProcessor::selectSnapshot (int slot)
{
    snapshots.select (slot);
}

void HordakRetroLabProcessor::copySnapshot (int from, int to)
{
    snapshots.copy (from, to);
}

void HordakRetroLabProcessor::morphSnapshots (float amount)
{
    snapshots.morph (amount);
}

juce::AudioProcessorEditor* HordakRetroLabProcessor::createEditor()
{
    return new HordakRetroLabEditor (*this);
}

void HordakRetroLabProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    hordak::state::PluginState state;
    snapshots.fillState (state);
    state.midi = midiLearn.assignments();
    state.midiNotes = midiLearn.noteAssignments();

    copyXmlToBinary (*hordak::state::toXml (state), destData);
}

void HordakRetroLabProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr)
        return;

    const auto state = hordak::state::fromXml (*xml);

    // A state with no parameters is ignored, its MIDI assignments included.
    if (! snapshots.restoreState (state))
        return;

    midiLearn.setAssignments (state.midi);
    midiLearn.setNoteAssignments (state.midiNotes);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HordakRetroLabProcessor();
}
