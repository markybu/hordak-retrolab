#include "TapeCompressor.h"

#include <algorithm>
#include <cmath>

namespace hordak::dsp
{

namespace
{
constexpr double rmsSeconds = 0.01;        // the RMS detector averages the power over about 10 ms
constexpr double smoothSeconds = 0.02;     // the makeup and the mix move over about 20 ms, as the other modules' mixes do
constexpr double floorPower = 1.0e-12;     // -120 dB: the power below which the level is not measured
constexpr double floorPeak = 1.0e-6;       // -120 dB for the peak detector
constexpr double peakHoldSeconds = 0.01;   // the peak detector's envelope lets go of a peak over about 10 ms

// The gain reduction, in dB and positive, for a level, from the soft-knee curve. Above the knee the level rises at the ratio's
// share of its rise over the threshold. Inside the knee it bends in between, so the gain changes smoothly into and out of the knee.
double reductionDbFor (double levelDb, double thresholdDb, double slope, double halfKneeDb, double kneeWidthDb) noexcept
{
    const auto over = levelDb - thresholdDb;

    if (over <= -halfKneeDb)
        return 0.0;

    if (over >= halfKneeDb)
        return slope * over;

    // Only reached when the knee is wider than zero, so the division is safe.
    const auto bend = over + halfKneeDb;
    return slope * bend * bend / (2.0 * kneeWidthDb);
}
} // namespace

void TapeCompressor::setSettings (const TapeCompressorSettings& newSettings) noexcept
{
    const auto switchingOn = newSettings.enabled && ! isEnabled();
    setEnabled (newSettings.enabled);

    current = newSettings;
    updateCoefficients();

    if (switchingOn)
    {
        // The detector and the gain start from rest, so that an old reduction does not come back with the module.
        meanSquare = 0.0;
        peakEnvelope = 0.0;
        gain = 1.0;
    }
}

void TapeCompressor::updateCoefficients() noexcept
{
    detector = current.detector == CompressorDetector::peak ? CompressorDetector::peak : CompressorDetector::rms;

    const auto ratio = juce::jlimit (1.0, 10.0, static_cast<double> (current.ratio));
    slope = 1.0 - 1.0 / ratio;

    thresholdDb = juce::jlimit (-40.0, 0.0, static_cast<double> (current.thresholdDb));

    kneeWidthDb = juce::jlimit (0.0, 12.0, static_cast<double> (current.kneeDb));
    halfKneeDb = 0.5 * kneeWidthDb;

    const auto attackSeconds = juce::jlimit (0.5, 100.0, static_cast<double> (current.attackMs)) * 0.001;
    const auto releaseSeconds = juce::jlimit (20.0, 1000.0, static_cast<double> (current.releaseMs)) * 0.001;
    attackCoefficient = std::exp (-1.0 / (attackSeconds * sampleRate));
    releaseCoefficient = std::exp (-1.0 / (releaseSeconds * sampleRate));
    rmsCoefficient = 1.0 - std::exp (-1.0 / (rmsSeconds * sampleRate));
    peakDecayCoefficient = std::exp (-1.0 / (peakHoldSeconds * sampleRate));
    smoothCoefficient = 1.0 - std::exp (-1.0 / (smoothSeconds * sampleRate));

    makeupTarget = std::pow (10.0, juce::jlimit (0.0, 24.0, static_cast<double> (current.makeupDb)) / 20.0);

    const auto drive = juce::jlimit (0.0, 1.0, static_cast<double> (current.drive));
    driveOn = drive > 0.0;
    driveAmount = 1.0 + 2.0 * drive;

    mixTarget = juce::jlimit (0.0, 1.0, static_cast<double> (current.mix));
}

void TapeCompressor::onPrepare()
{
    updateCoefficients();
    onReset();
}

void TapeCompressor::onReset()
{
    meanSquare = 0.0;
    peakEnvelope = 0.0;
    gain = 1.0;
    makeupNow = makeupTarget;
    mixNow = mixTarget;
}

void TapeCompressor::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin (buffer.getNumChannels(), 2);

    if (samples <= 0 || channels <= 0)
        return;

    auto* left = buffer.getWritePointer (0);
    auto* right = channels > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int sample = 0; sample < samples; ++sample)
    {
        const auto a = static_cast<double> (left[sample]);
        const auto b = right != nullptr ? static_cast<double> (right[sample]) : a;

        // The level of the pair: the average power for RMS, the larger of the two peaks for Peak. A NaN fails the comparisons,
        // so that it reads as the floor, and the RMS average is restarted from it.
        double levelDb = 0.0;

        if (detector == CompressorDetector::peak)
        {
            // The envelope takes each new peak at once, and lets go of it over about 10 ms, so the reduction follows the peaks.
            const auto peak = std::max (std::abs (a), std::abs (b));
            peakEnvelope = std::max (peak, peakEnvelope * peakDecayCoefficient);
            levelDb = 20.0 * std::log10 (peakEnvelope > floorPeak ? peakEnvelope : floorPeak);
        }
        else
        {
            meanSquare += ((a * a + b * b) * 0.5 - meanSquare) * rmsCoefficient;

            if (! (meanSquare >= 0.0))
                meanSquare = 0.0;

            levelDb = 10.0 * std::log10 (meanSquare > floorPower ? meanSquare : floorPower);
        }

        // The target gain: the reduction from the curve, as a linear factor.
        const auto reduction = reductionDbFor (levelDb, thresholdDb, slope, halfKneeDb, kneeWidthDb);
        const auto target = std::pow (10.0, -reduction / 20.0);

        // The gain comes down at the attack and goes back up at the release.
        const auto coefficient = target < gain ? attackCoefficient : releaseCoefficient;
        gain = target + coefficient * (gain - target);

        makeupNow += (makeupTarget - makeupNow) * smoothCoefficient;
        mixNow += (mixTarget - mixNow) * smoothCoefficient;

        const auto amount = gain * makeupNow;

        for (int channel = 0; channel < channels; ++channel)
        {
            auto* data = channel == 0 ? left : right;
            const auto dry = static_cast<double> (data[sample]);
            auto wet = dry * amount;

            // The tape drive: a soft clip that is linear for small levels, and bounded for large ones.
            if (driveOn)
                wet = std::tanh (wet * driveAmount) / driveAmount;

            data[sample] = static_cast<float> (dry + mixNow * (wet - dry));
        }
    }
}

} // namespace hordak::dsp
