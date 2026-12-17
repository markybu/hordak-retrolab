#pragma once

#include <JuceHeader.h>

#include <atomic>

namespace hordak::dsp
{

//==============================================================================
// The modules whose output the interface shows on a VU meter, one meter on each module card of the MODULES page. The order is the
// order of the enum, and each stage has one slot.
enum class MeteredStage : int
{
    preamp = 0,
    noise,
    saturation,
    digital,
    codec,
    delay,
    space,
    compressor,
    count
};

//==============================================================================
// The level of each metered stage: the mean square of its output (its power, which is the square of its RMS level), averaged over
// about 30 ms. The signal chain writes a slot once per block on the audio thread, and the interface reads it on the message thread,
// so each slot is an atomic. A slot reads 0 until its stage has run.
class StageLevels
{
public:
    StageLevels();

    // Sets the averaging from the sample rate, and clears the slots. Not real-time safe: call it from prepare.
    void prepare (double newSampleRate) noexcept;

    // Real-time safe. Clears every slot, so that the meters start from silence.
    void reset() noexcept;

    // Real-time safe. Adds one block of the stage's output to its average: the first count samples of the first channels channels of
    // the buffer.
    void record (MeteredStage stage, const juce::AudioBuffer<float>& buffer, int channels, int count) noexcept;

    // Real-time safe, and may be read from any thread.
    float getMeanSquare (MeteredStage stage) const noexcept;

private:
    static constexpr int stageCount = static_cast<int> (MeteredStage::count);

    double sampleRate = 44100.0;
    double averagingSeconds = 0.03;     // the average follows the output over about this long
    std::atomic<float> meanSquares[stageCount];
};

} // namespace hordak::dsp
