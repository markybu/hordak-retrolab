#pragma once

#include "DspCommon.h"
#include "GainStage.h"
#include "NoiseEngine.h"
#include "TapeStop.h"
#include "VinylSettings.h"
#include "WowFlutter.h"

#include <array>
#include <vector>

namespace hordak::dsp
{

//==============================================================================
// The vinyl section (phase 5): surface, warp, spin-down, the pressing's bandwidth and the stereo groove. It sits after
// the input gain and before the tape preamp, on the wet path only. The dry signal of the Dry/Wet mix is taken before
// this section, so it does not pass through it, and the vinyl gains change only the wet level.
//
// Design rules
//   - prepare() allocates everything: the delay ring, the scratch buffers and the coefficient tables. setSettings()
//     and process() never allocate and never lock. process() flushes denormals with juce::ScopedNoDenormals.
//   - The latency is the WowFlutter centre delay plus the TapeStop rest latency (336 samples at 48 kHz). It is the
//     same whatever the settings, so the host latency does not move when a control does.
//   - At default settings (VinylSettings::isDefault) and with no transition running, process() does no DSP. It only
//     keeps the input delayed by the latency, in the ring that is also the warm-up history.
//   - A change between default and active is a 20 ms crossfade between the delayed input and the processed signal.
//     Before the processing switches on from rest, it is warmed up on the last latency samples of the ring, so the
//     wow, the tape and the filters are in a steady state when the crossfade starts.
//   - The engine stays active while the turntable is stopped or restarting, and while the gains are still ramping,
//     so a control released early does not cut a ramp short.
//
// Mapping of the controls
//   mechanicalNoise  a NoiseEngine of type vinylSurface: surface noise and rumble. Amount = mechanicalNoise + wear / 2.
//   electricalNoise  a NoiseEngine of type electricalHum: the mains hum, at its amount.
//   dust             a NoiseEngine of type vinylCrackle: density 2 + 60 * dust clicks per second, amount = dust.
//   scratch          a second vinylCrackle engine: density 0.1 + 0.4 * scratch texture, amount = scratch / 2 and the
//                    widest spread of click levels (randomness 1), so most scratches are quiet and a few are loud.
//   wear             an extra high-frequency loss, a lowpass from 20 kHz at no wear down to 5 kHz at full wear, and
//                    the surface noise above.
//   warp             a WowFlutter used as a slow wobble: the wow only (flutter depth 0), at 0.4 Hz, with depth = warp.
//                    Its depth wanders at random, from the SmoothRandom inside WowFlutter.
//   spinDown         a TapeStop. Its trigger rising stops the turntable over 4 s (2 bars at 120 BPM, a cosine speed
//                    curve, so the pitch falls smoothly). Falling restarts it over 0.5 s. The output reaches silence
//                    as the speed reaches zero, because TapeStop fades its output below 10 % speed (that fade follows
//                    the read speed, not a separate envelope).
//   year, rpm        two biquads: a lowpass for the high-frequency loss and a highpass for the low-frequency rolloff.
//                    The table holds their coefficients for the year buckets 1920, 1930, ..., 2020 and the three
//                    speeds 33, 45 and 78. Between two buckets the coefficients are interpolated in setSettings. The
//                    interpolated pairs stay stable: the stability region of a second-order section is convex.
//                    The high cut is 4 kHz in 1920 and 20 kHz in 2020, geometrically, and rises with the speed
//                    (33 x1.0, 45 x1.2, 78 x1.5). The low cut is 120 Hz in 1920 and 20 Hz in 2020, and falls with the
//                    speed (33 x1.0, 45 x0.8, 78 x0.5).
//   stereo           groove crosstalk: each channel takes 0.2 * stereo of the other channel. Zero leaves the channels
//                    untouched, bit for bit.
//   inputGainDb, outputGainDb   linear gains, each on a 20 ms ramp (GainStage).
class VinylEngine final
{
public:
    // Allocates. Not real-time safe. Call from prepareToPlay.
    void prepare (double sampleRate, int maximumBlockSize, int numChannels);

    // Clears the delay, the history and the modules. Not real-time safe.
    void reset() noexcept;

    // Real-time safe. Call once per block. Changes the coefficients, never the buffers.
    void setSettings (const VinylSettings& newSettings) noexcept;

    // Real-time safe. Processes the buffer in place. Uses buffer.getNumChannels(), up to two channels.
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // The latency of the section, in samples. Constant after prepare(), whatever the settings.
    int getLatencySamples() const noexcept { return latencySamples; }

    // The clicks the dust engine has started since the last reset, at 2 + 60 * dust per second. Diagnostic for the tests;
    // the DSP does not read it.
    int getDustClicks() const noexcept { return dustCrackle.getCrackleStarts(); }

    // The rate of the warp in use, in Hz (0.4 by design). The interface pulses the Warp ring at it.
    double getWarpRateHz() const noexcept { return warp.getWowRateHz(); }

private:
    // The five coefficients of one section, b0, b1, b2, a1 and a2, normalised with a0 = 1.
    using Coefficients = std::array<float, 5>;

    // One direct form I section, with its own state for each of the two channels.
    struct Section
    {
        Coefficients c { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        std::array<float, 2> x1 {}, x2 {}, y1 {}, y2 {};

        float process (int channel, float x) noexcept
        {
            const auto ch = static_cast<size_t> (channel);
            const auto y = c[0] * x + c[1] * x1[ch] + c[2] * x2[ch] - c[3] * y1[ch] - c[4] * y2[ch];
            x2[ch] = x1[ch];
            x1[ch] = x;
            y2[ch] = y1[ch];
            y1[ch] = y;
            return y;
        }

        void reset() noexcept
        {
            x1.fill (0.0f);
            x2.fill (0.0f);
            y1.fill (0.0f);
            y2.fill (0.0f);
        }
    };

    static constexpr int yearBuckets = 11;     // 1920, 1930, ..., 2020
    static constexpr int speeds = 3;           // 33, 45 and 78 RPM

    void processChunk (juce::AudioBuffer<float>& buffer, int channels, int count) noexcept;
    void delayInput (const juce::AudioBuffer<float>& buffer, int channels, int count) noexcept;
    void warmUp (int channels) noexcept;
    void runChain (juce::AudioBuffer<float>& buffer, int channels) noexcept;
    bool wantsProcessing() const noexcept;
    bool spinStillMoving() const noexcept;
    void setYearAndSpeed (int year, int rpm) noexcept;
    void setWear (float wear) noexcept;

    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    int latencySamples = 0;

    VinylSettings settings;
    bool spinEngaged = false;               // the spin-down trigger, at or above one half
    float appliedWear = -1.0f;              // the wear the high-frequency loss was last set for

    WowFlutter warp;
    TapeStop spin;
    NoiseEngine surface;
    NoiseEngine hum;
    NoiseEngine dustCrackle;
    NoiseEngine scratchCrackle;
    GainStage inputGain;
    GainStage outputGain;

    // The coefficient table, computed in prepare(): [year bucket][speed index][0 = high cut, 1 = low cut].
    std::array<std::array<std::array<Coefficients, 2>, speeds>, yearBuckets> table {};
    Section highCut;                        // the pressing's high-frequency loss, from the table
    Section lowCut;                         // the pressing's low-frequency rolloff, from the table
    Section wearCut;                        // the groove wear, computed when the wear changes
    int appliedYear = -1;
    int appliedSpeed = -1;

    // The ring holds the last latencySamples input samples per channel. Read in order it is the delayed input, and
    // it is the history for the warm-up.
    std::vector<float> ring[2];
    int ringPosition = 0;

    juce::AudioBuffer<float> dryCopy;       // the delayed input, two channels
    juce::AudioBuffer<float> warmBuffer;    // the history, read in order for the warm-up
    bool engineOn = false;                  // the processed path is the target of the crossfade
    juce::SmoothedValue<float> mix { 0.0f };    // 1 is fully processed, 0 is the delayed input
};

} // namespace hordak::dsp
