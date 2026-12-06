#pragma once

#include "DspCommon.h"

#include <atomic>

namespace hordak::dsp
{

//==============================================================================
// Contract shared by every module in the signal chain.
//
//   prepare()    allocates. Not real-time safe. Call it from prepareToPlay only.
//   setEnabled() is cheap, thread-safe and may be called every block.
//   process()    is real-time safe: no allocation, no locks, no file I/O.
//
// ON/OFF is a 20 ms crossfade between the dry input and the wet result. The dry copy
// is delayed by the module's latency, so bypass and crossfade stay sample-aligned with
// the wet path, and the reported latency does not change with the switch state.
// A module's onProcess() must therefore delay its own output by the latency it reports.
// While a module is fully off, onProcess() is not called and it costs no CPU.
class ModuleBase
{
public:
    ModuleBase() = default;
    virtual ~ModuleBase() = default;

    // Allocates. Not real-time safe.
    void prepare (double newSampleRate, int newMaxBlockSize, int newNumChannels);

    // Clears the delay lines and the crossfade state. Not real-time safe.
    void reset();

    void setEnabled (bool shouldBeOn) noexcept
    {
        enabled.store (shouldBeOn, std::memory_order_relaxed);
    }

    bool isEnabled() const noexcept
    {
        return enabled.load (std::memory_order_relaxed);
    }

    // Real-time safe. Long buffers are split into blocks of at most maxBlockSize samples.
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // Latency this module adds, in samples. Valid after prepare().
    int getLatencySamples() const noexcept
    {
        return latencySamples;
    }

protected:
    // Allocate and set up everything the module needs. sampleRate, maxBlockSize and
    // numChannels are already set when this runs.
    virtual void onPrepare() = 0;
    virtual void onReset() {}

    // Latency of the wet path. Called once, after onPrepare().
    virtual int computeLatencySamples() const
    {
        return 0;
    }

    // Wet path, in place. Only called while the module is on or fading.
    // The buffer never has more samples than maxBlockSize.
    virtual void onProcess (juce::AudioBuffer<float>& buffer) noexcept = 0;

    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    int numChannels = 2;

private:
    void processChunk (juce::AudioBuffer<float>& buffer) noexcept;
    void syncMixTarget() noexcept;

    std::atomic<bool> enabled { false };
    bool mixTargetOn = false;
    juce::SmoothedValue<float> mix { 0.0f };
    juce::AudioBuffer<float> dryCopy;
    SampleDelay dryDelay;
    int latencySamples = 0;
};

} // namespace hordak::dsp
