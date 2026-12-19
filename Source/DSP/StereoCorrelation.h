#pragma once

#include <JuceHeader.h>

#include <atomic>

namespace hordak::dsp
{

//==============================================================================
// The stereo correlation of the output, from -1 to +1: +1 when the two channels carry the same signal, 0 when they are unrelated, and
// -1 when one is the inverse of the other, so that they cancel in mono. The products of the channels are averaged over about 0.3 s.
// A block in which both channels are quieter than -100 dB clears the averages, so the reading falls to 0 at once. The output is
// measured once per block on the audio thread, and the interface reads the result on the message thread, through an atomic.
class StereoCorrelation
{
public:
    // Sets the averaging from the sample rate, and clears the averages. Not real-time safe: call it from prepareToPlay.
    void prepare (double newSampleRate) noexcept;

    // Real-time safe. Clears the averages, so the reading starts from 0.
    void reset() noexcept;

    // Real-time safe. Measures the first numSamples of the buffer's first two channels. With one channel, the two channels are taken
    // to be the same, so the reading is +1 while the signal plays.
    void process (const juce::AudioBuffer<float>& buffer, int numSamples) noexcept;

    // Real-time safe, and may be read from any thread: the last reading, from -1 to +1.
    float getCorrelation() const noexcept;

private:
    double sampleRate = 44100.0;
    double averagingSeconds = 0.3;   // the averages follow the output over about this long
    double meanLeftRight = 0.0;      // the averages of left times right, of left squared, and of right squared
    double meanLeftSquare = 0.0;
    double meanRightSquare = 0.0;
    std::atomic<float> correlation { 0.0f };
};

} // namespace hordak::dsp
