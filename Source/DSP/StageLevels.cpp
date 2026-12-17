#include "StageLevels.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
    std::size_t slotOf (MeteredStage stage) noexcept
    {
        return static_cast<std::size_t> (static_cast<int> (stage));
    }
}

StageLevels::StageLevels()
{
    reset();
}

void StageLevels::prepare (double newSampleRate) noexcept
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    reset();
}

void StageLevels::reset() noexcept
{
    for (auto& meanSquare : meanSquares)
        meanSquare.store (0.0f, std::memory_order_relaxed);
}

void StageLevels::record (MeteredStage stage, const juce::AudioBuffer<float>& buffer, int channels, int count) noexcept
{
    if (count <= 0 || channels <= 0)
        return;

    double sum = 0.0;

    for (int channel = 0; channel < channels; ++channel)
    {
        const auto* data = buffer.getReadPointer (channel);

        for (int sample = 0; sample < count; ++sample)
            sum += static_cast<double> (data[sample]) * static_cast<double> (data[sample]);
    }

    const auto blockMeanSquare = sum / (static_cast<double> (channels) * static_cast<double> (count));

    // The average moves towards the block by the share of the averaging time that the block covers.
    const auto share = 1.0 - std::exp (-static_cast<double> (count) / (averagingSeconds * sampleRate));
    auto& slot = meanSquares[slotOf (stage)];
    const auto previous = static_cast<double> (slot.load (std::memory_order_relaxed));
    slot.store (static_cast<float> (previous + (blockMeanSquare - previous) * share), std::memory_order_relaxed);
}

float StageLevels::getMeanSquare (MeteredStage stage) const noexcept
{
    return meanSquares[slotOf (stage)].load (std::memory_order_relaxed);
}

} // namespace hordak::dsp
