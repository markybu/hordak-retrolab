#pragma once

#include <JuceHeader.h>

#include <atomic>
#include <vector>

#include "DSP/SignalChain.h"
#include "Parameters/ParameterCache.h"
#include "Parameters/PluginState.h"
#include "UI/SnapshotSlots.h"

//==============================================================================
// HORDAK RETROLAB audio processor (phase 5). It runs the signal chain with the parameters, keeps the plugin's state (the
// live settings, the A and B settings and the MIDI assignments), and gives the interface what it shows: the meter peaks,
// the modulation rates in use, and the MIDI learn.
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
    bool acceptsMidi() const override { return true; }     // controller messages drive the MIDI learn assignments
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    // The presets live in the plugin's own preset browser, so the host sees one program. VST3 validators require it to have a name.
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    //==========================================================================
    // For the interface, on the message thread. Each meter takes the peak since its last call, as a linear gain.
    float takeInputPeak() noexcept;
    float takeOutputPeak() noexcept;

    // The mean square of a metered stage's output, for its VU meter (see dsp::StageLevels). Read on the message thread.
    float getStageMeanSquare (hordak::dsp::MeteredStage stage) const noexcept;

    // The rates of the modulation in use, in Hz. The interface pulses its rings at them.
    enum class Modulation { wow, flutter, drift, warp };
    float getModulationRateHz (Modulation which) const noexcept;

    // The host tempo in beats per minute, or 0 when the host gives none. The tape deck's stop takes its length from it.
    float getHostTempoBpm() const noexcept;

    // MIDI learn. The next controller message after startMidiLearn is assigned to the parameter, and the parameter keeps
    // only that controller. A parameter with no controller returns -1 from getMidiController.
    void startMidiLearn (const juce::String& parameterId);
    void cancelMidiLearn();
    bool isMidiLearning (const juce::String& parameterId) const;
    bool isMidiLearning() const;
    int getMidiController (const juce::String& parameterId) const;
    void clearMidiAssignment (const juce::String& parameterId);
    void clearAllMidiAssignments();

    // The A and B settings. Each one is a complete set of parameters, saved with the plugin's state. The live settings
    // belong to the active slot.
    int getActiveSnapshot() const;
    bool isMorphing() const noexcept { return morphing; }   // true while the morph is between its two ends
    void selectSnapshot (int slot);
    void copySnapshot (int from, int to);
    void morphSnapshots (float amount);   // 0 is A, 1 is B; the first move stores the live settings in the active slot

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void raisePeak (std::atomic<float>& peak, float value) noexcept;
    void handleMidi (const juce::MidiBuffer& midi) noexcept;
    int parameterIndexOf (const juce::String& parameterId) const;
    std::vector<hordak::state::MidiAssignment> midiAssignments() const;
    void setMidiAssignments (const std::vector<hordak::state::MidiAssignment>& assignments);

    void endMorph();                                  // ends a morph, restoring the active slot's settings first
    juce::ValueTree settledSnapshot (int slot) const;  // a slot's settings, as they are when no morph runs

    hordak::dsp::SignalChain chain;
    hordak::params::ParameterCache parameterCache;

    hordak::ui::SnapshotSlots<juce::ValueTree> snapshots;
    bool morphing = false;

    // The parameters that a controller can drive, in the order of the layout, with their pointers. Built once in the
    // constructor, so the audio thread reads them without a lock.
    std::vector<juce::String> parameterIds;
    std::vector<juce::RangedAudioParameter*> midiParameters;
    std::atomic<int> learningIndex { -1 };                     // the parameter waiting for a controller, or -1
    std::atomic<int> controllerTargets[128];                    // for each controller, the parameter index, or -1

    std::atomic<float> inputPeak { 0.0f };
    std::atomic<float> outputPeak { 0.0f };
    std::atomic<float> hostTempoBpm { 0.0f };                   // the host tempo, or 0 when the host gives none
    std::atomic<float> modulationRates[4];                      // wow, flutter, drift, warp

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HordakRetroLabProcessor)
};
