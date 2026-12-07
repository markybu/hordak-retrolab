#pragma once

#include "ModuleBase.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for the stereo module. Width is a factor (0 to 2), and Correlation is a fraction (0 to 1).
struct StereoSettings
{
    bool enabled = false;
    float width = 1.0f;         // 0: mono, 1: unchanged, 2: the side signal doubled
    float correlation = 1.0f;   // how much the wow and flutter of the two sides move together. Used while enabled
};

//==============================================================================
// Mid/side width. The mid (the sum of the channels) stays, and the side (their difference) is scaled by the width.
// The width is ramped over 20 ms, and at exactly 1 the signal passes untouched. The helper does not switch itself
// on or off, so the global control can use it without an ON switch. A mono buffer is left alone.
class StereoImage
{
public:
    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    void setWidth (float newWidth) noexcept;     // a factor, 0 to 2
    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    juce::SmoothedValue<float> width { 1.0f };
};

//==============================================================================
// The stereo module: a ModuleBase with its own ON switch, around a StereoImage.
class StereoWidth final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const StereoSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    StereoImage image;
};

} // namespace hordak::dsp
