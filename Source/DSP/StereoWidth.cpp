#include "StereoWidth.h"

namespace hordak::dsp
{

void StereoImage::prepare (double sampleRate) noexcept
{
    width.reset (sampleRate, 0.02);
    width.setCurrentAndTargetValue (1.0f);
}

void StereoImage::reset() noexcept
{
    // Keeps the width that was set last, with no ramp.
    width.setCurrentAndTargetValue (width.getTargetValue());
}

void StereoImage::setWidth (float newWidth) noexcept
{
    const auto clamped = juce::jlimit (0.0f, 2.0f, newWidth);

    // Setting the same target again could restart the ramp, so only a change is passed on.
    if (! juce::exactlyEqual (clamped, width.getTargetValue()))
        width.setTargetValue (clamped);
}

void StereoImage::process (juce::AudioBuffer<float>& buffer) noexcept
{
    if (buffer.getNumChannels() < 2)
        return;

    // At exactly 1 the mid/side round trip would change the last bits, so the signal passes untouched.
    if (! width.isSmoothing() && juce::exactlyEqual (width.getCurrentValue(), 1.0f))
        return;

    const auto numSamples = buffer.getNumSamples();
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (1);

    for (int n = 0; n < numSamples; ++n)
    {
        const auto scale = width.getNextValue();
        const auto mid = 0.5f * (left[n] + right[n]);
        const auto side = 0.5f * (left[n] - right[n]) * scale;

        left[n] = mid + side;
        right[n] = mid - side;
    }
}

//==============================================================================
void StereoWidth::onPrepare()
{
    image.prepare (sampleRate);
}

void StereoWidth::onReset()
{
    image.reset();
}

void StereoWidth::setSettings (const StereoSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);
    image.setWidth (newSettings.width);
}

void StereoWidth::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    image.process (buffer);
}

} // namespace hordak::dsp
