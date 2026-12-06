#pragma once

#include <JuceHeader.h>

#include "DSP/SignalChain.h"
#include "Parameters/ParameterCache.h"

//==============================================================================
// HORDAK RETROLAB audio processor. Phase 2, increment 2a: input and output gain run
// through the signal chain, with parameters from the parameter layout. The other
// modules join the chain in later increments.
class HordakRetroLabProcessor : public juce::AudioProcessor
{
public:
    HordakRetroLabProcessor();
    ~HordakRetroLabProcessor() override = default;

    void prepareToPlay (double newSampleRate, int newSamplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    hordak::dsp::SignalChain chain;
    hordak::params::ParameterCache parameterCache;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HordakRetroLabProcessor)
};
