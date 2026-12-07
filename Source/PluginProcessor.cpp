#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters/ParameterLayout.h"

HordakRetroLabProcessor::HordakRetroLabProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    parameterCache.bind (apvts);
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

void HordakRetroLabProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto channel = getTotalNumInputChannels(); channel < getTotalNumOutputChannels(); ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    hordak::dsp::SignalSettings settings;
    parameterCache.read (settings);

    // The host tempo, when the host gives one. Sync uses it; without it, Sync uses its own Tempo value.
    if (auto* hostPlayHead = getPlayHead())
        if (const auto position = hostPlayHead->getPosition())
            if (const auto bpm = position->getBpm())
                settings.hostTempoBpm = *bpm;
    chain.setSettings (settings);
    chain.process (buffer);
}

juce::AudioProcessorEditor* HordakRetroLabProcessor::createEditor()
{
    return new HordakRetroLabEditor (*this);
}

void HordakRetroLabProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();

    if (auto xml = std::unique_ptr<juce::XmlElement> (state.createXml()))
        copyXmlToBinary (*xml, destData);
}

void HordakRetroLabProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = std::unique_ptr<juce::XmlElement> (getXmlFromBinary (data, sizeInBytes)))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HordakRetroLabProcessor();
}
