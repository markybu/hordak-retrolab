#pragma once

#include "ModuleBase.h"

namespace hordak::dsp
{

// The detector. RMS follows the average power of the signal over about 10 ms, so it reacts to the body of the sound, as a tape
// machine's compressor does. Peak follows each peak, so it reacts to the transients of a drum or a pluck.
enum class CompressorDetector : int
{
    rms = 0,
    peak,
    count
};

struct TapeCompressorSettings
{
    bool enabled = false;                       // the module's switch: on starts the compressor, off stops it
    CompressorDetector detector = CompressorDetector::rms;
    float thresholdDb = -18.0f;                 // -40 to 0 dB: the level above which the gain comes down
    float ratio = 4.0f;                         // 1 to 10: how far the level may rise above the threshold, for each dB it is over
    float attackMs = 10.0f;                     // 0.5 to 100 ms: how fast the gain comes down when the level rises
    float releaseMs = 200.0f;                   // 20 to 1000 ms: how fast the gain comes back when the level falls
    float kneeDb = 6.0f;                        // 0 to 12 dB: the width of the soft knee around the threshold; 0 is a hard knee
    float makeupDb = 0.0f;                      // 0 to 24 dB: gain after the compression, to make up the level that was taken away
    float drive = 0.2f;                         // 0 to 1: tape saturation after the gain, which rounds off the peaks
    float mix = 1.0f;                           // 0 to 1: the compressed signal over the dry one; less than 1 is parallel compression
};

//==============================================================================
// Tape-style compressor. The level is measured on both channels together, so the image does not move. The gain comes from a
// soft-knee curve, and it is smoothed by an attack when it comes down and a release when it comes back. Makeup gain follows,
// then the tape drive, and the mix blends the result with the dry signal.
//
// The latency is zero: the module takes no look-ahead, so the dry and wet signals are in step without any delay.
class TapeCompressor final : public ModuleBase
{
public:
    // Real-time safe. Call once per block. Turning the module on starts the detector and the gain from rest.
    void setSettings (const TapeCompressorSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    void updateCoefficients() noexcept;

    TapeCompressorSettings current;     // the settings as they were set; the limits are applied where they are used

    // Derived from the settings.
    CompressorDetector detector = CompressorDetector::rms;
    double thresholdDb = -18.0;
    double slope = 0.75;                // 1 - 1/ratio: the share of the rise above the threshold that the gain takes away
    double kneeWidthDb = 0.0;           // the width of the soft knee
    double halfKneeDb = 0.0;            // half of it, the distance from the threshold to either end of the knee
    double attackCoefficient = 0.0;     // the one-pole coefficients of the gain, for a fall and for a rise
    double releaseCoefficient = 0.0;
    double rmsCoefficient = 0.0;        // the RMS detector's average, over about 10 ms
    double peakDecayCoefficient = 0.0;  // the peak detector's envelope lets go of a peak over about 10 ms
    double makeupTarget = 1.0;          // linear
    double mixTarget = 1.0;
    double driveAmount = 1.0;           // the gain before the saturation; 1 is no drive
    bool driveOn = false;
    double smoothCoefficient = 1.0;     // for the makeup and the mix, which move over about 20 ms

    // The state the processing moves.
    double meanSquare = 0.0;            // the RMS detector's average, of both channels
    double peakEnvelope = 0.0;          // the peak detector's envelope, of the larger channel
    double gain = 1.0;                  // the gain now, linear, from 0 to 1
    double makeupNow = 1.0;
    double mixNow = 1.0;
};

} // namespace hordak::dsp
