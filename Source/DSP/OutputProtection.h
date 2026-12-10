#pragma once

#include "DspCommon.h"

#include <vector>

namespace hordak::dsp
{

//==============================================================================
// Output protection: a stereo-linked lookahead limiter that keeps the output at or below full scale (0 dBFS).
// The lookahead is 1 ms, so the gain is already down when a peak leaves the module. The gain falls along a straight
// line into each peak, which avoids the distortion of a hard clipper, and it recovers over about 100 ms, so a transient
// is held to full scale but not flattened. The lookahead is reported as latency whether the module is on or off. Off,
// the output is the input delayed by that latency, bit for bit. The limiter always runs, so switching it on has no
// stale gain or memory, and the change itself is a 20 ms fade.
class OutputProtection
{
public:
    // Allocates. Not real-time safe. Call from prepare.
    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    // Real-time safe. True turns the protection on, false off. The change fades over 20 ms.
    void setEnabled (bool shouldBeOn) noexcept;

    // Real-time safe. Processes the buffer in place. The buffer must hold no more than maxBlockSize samples.
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // The lookahead, in samples. It is reported whether the protection is on or off.
    int getLatencySamples() const noexcept { return lookaheadSamples; }

private:
    int lookaheadSamples = 48;
    int maxBlockSize = 512;
    int ringSize = 49;
    int ringHead = 0;

    std::vector<float> gainRing;        // the required gain of each of the last lookahead + 1 samples
    std::vector<float> slopes;          // d / lookahead, for d = 0 to lookahead
    float gain = 1.0f;                  // the gain applied to the current sample
    float releaseCoefficient = 0.0f;    // the per-sample factor of the recovery towards unity gain

    SampleDelay delay;                  // the input, delayed by the lookahead, which the gain is applied to
    juce::AudioBuffer<float> delayed;
    juce::SmoothedValue<float> amount { 1.0f };   // 1 with the protection on, 0 off, ramped over 20 ms
    bool targetOn = true;
};

} // namespace hordak::dsp
