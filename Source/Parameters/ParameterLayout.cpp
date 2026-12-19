#include "ParameterLayout.h"
#include "ParameterIDs.h"

#include "../DSP/NoiseEngine.h"
#include "../DSP/Saturation.h"
#include "../DSP/DigitalDegradation.h"
#include "../DSP/Codec.h"
#include "../DSP/WowFlutter.h"
#include "../DSP/TapeStop.h"
#include "../DSP/SpaceReverb.h"
#include "../DSP/TapeDelay.h"
#include "../DSP/TapeCompressor.h"

#include <cmath>
#include <cstddef>
#include <iterator>

namespace hordak::params
{

namespace
{
    // Choice lists, in the order of the master specification. The type list must match dsp::NoiseType.
    constexpr const char* const noiseTypeNames[] {
        "Vinyl Crackle", "Vinyl Surface Noise", "Cassette Hiss", "VHS Noise", "Analog Tape Hiss",
        "Electrical Hum", "Studio Room Noise", "Static Noise", "Dust and Random Transient Crackles"
    };

    constexpr const char* const noiseRoutingNames[] { "Pre", "Post" };

    static_assert (std::size (noiseTypeNames) == static_cast<std::size_t> (dsp::NoiseType::count),
                   "the choice list must match dsp::NoiseType");

    // Saturation types, in the order of the master specification. The first is shown as "Tape" (Docs/PARAMETERS.md).
    constexpr const char* const saturationTypeNames[] {
        "Tape", "Tube Saturation", "Transistor", "Analog Console",
        "Soft Clipping", "Hard Clipping", "Fuzz", "Warm Overdrive"
    };

    static_assert (std::size (saturationTypeNames) == static_cast<std::size_t> (dsp::SaturationType::count),
                   "the choice list must match dsp::SaturationType");

    // Digital interpolation. The spec asks for "adjustable interpolation" without naming the options (Docs/PARAMETERS.md).
    constexpr const char* const digitalInterpNames[] { "Hold", "Linear" };

    static_assert (std::size (digitalInterpNames) == static_cast<std::size_t> (dsp::DigitalInterpolation::count),
                   "the choice list must match dsp::DigitalInterpolation");

    // Wow and flutter length: the beats in one wow cycle when Sync is on. The default is "1 beat" (proposed).
    constexpr const char* const wowFlutterLengthNames[] { "1/2 beat", "1 beat", "2 beats", "4 beats", "8 beats" };

    static_assert (std::size (wowFlutterLengthNames) == static_cast<std::size_t> (dsp::wowFlutterLengthCount),
                   "the choice list must match dsp::wowFlutterLengthCount");

    // Tape stop length, in bars of the host tempo. The default, 1 bar, is the proposal in Docs/PARAMETERS.md.
    constexpr const char* const tapeStopLengthNames[] { "8 bars", "4 bars", "2 bars", "1 bar", "1/2 bar", "1/4 bar" };

    static_assert (std::size (tapeStopLengthNames) == static_cast<std::size_t> (dsp::tapeStopLengthCount),
                   "the choice list must match dsp::tapeStopLengthCount");

    // Space types, in the order of Docs/PARAMETERS.md. The default is Vintage Plate. The list must match dsp::SpaceType.
    constexpr const char* const spaceTypeNames[] {
        "Small Room", "Vintage Plate", "Spring-inspired", "Hall", "Tape Echo-inspired Ambience", "Lo-Fi Room", "Dark Space"
    };

    static_assert (std::size (spaceTypeNames) == static_cast<std::size_t> (dsp::SpaceType::count),
                   "the choice list must match dsp::SpaceType");

    // The delay's Type and Sync note values, in the order of dsp::TapeDelayType and the Division list of the delay.
    constexpr const char* const delayTypeNames[] { "60s", "70s", "Dub" };

    static_assert (std::size (delayTypeNames) == static_cast<std::size_t> (dsp::TapeDelayType::count),
                   "the choice list must match dsp::TapeDelayType");

    constexpr const char* const delayDivisionNames[] { "1/16", "1/8", "1/8 dotted", "1/4", "1/4 dotted", "1/2" };

    static_assert (std::size (delayDivisionNames) == static_cast<std::size_t> (dsp::tapeDelayDivisionCount),
                   "the choice list must match dsp::tapeDelayDivisionCount");

    // The compressor's detector, in the order of dsp::CompressorDetector. RMS is the default.
    constexpr const char* const compressorDetectorNames[] { "RMS", "Peak" };

    static_assert (std::size (compressorDetectorNames) == static_cast<std::size_t> (dsp::CompressorDetector::count),
                   "the choice list must match dsp::CompressorDetector");

    juce::ParameterID makeID (const char* identifier)
    {
        return juce::ParameterID { identifier, 1 };
    }

    template <std::size_t N>
    juce::StringArray toStringArray (const char* const (&names)[N])
    {
        juce::StringArray choices;

        for (const char* name : names)
            choices.add (name);

        return choices;
    }

    std::unique_ptr<juce::AudioParameterFloat> makeGainParameter (const char* identifier, const char* name)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f),
                                                            0.0f,
                                                            juce::AudioParameterFloatAttributes().withLabel ("dB"));
    }

    // A decibel value between two limits. Saturation Drive uses 0 to 24 dB, a range proposed in Docs/PARAMETERS.md.
    std::unique_ptr<juce::AudioParameterFloat> makeDecibelParameter (const char* identifier, const char* name,
                                                                     float minDb, float maxDb, float defaultDb)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (minDb, maxDb, 0.01f),
                                                            defaultDb,
                                                            juce::AudioParameterFloatAttributes().withLabel ("dB"));
    }

    std::unique_ptr<juce::AudioParameterBool> makeToggleParameter (const char* identifier, const char* name,
                                                                   bool defaultOn)
    {
        return std::make_unique<juce::AudioParameterBool> (makeID (identifier), name, defaultOn);
    }

    std::unique_ptr<juce::AudioParameterChoice> makeChoiceParameter (const char* identifier, const char* name,
                                                                     const juce::StringArray& choices, int defaultIndex)
    {
        return std::make_unique<juce::AudioParameterChoice> (makeID (identifier), name, choices, defaultIndex);
    }

    // A percentage from 0 to 100, shown with a % sign. The DSP takes fractions; ParameterCache divides by 100.
    std::unique_ptr<juce::AudioParameterFloat> makePercentParameter (const char* identifier, const char* name,
                                                                     float defaultPercent)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
                                                            defaultPercent,
                                                            juce::AudioParameterFloatAttributes().withLabel ("%"));
    }

    // A bipolar percentage from -100 to 100, as used by Saturation Bias. ParameterCache divides by 100.
    std::unique_ptr<juce::AudioParameterFloat> makeBipolarPercentParameter (const char* identifier, const char* name,
                                                                            float defaultPercent)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f),
                                                            defaultPercent,
                                                            juce::AudioParameterFloatAttributes().withLabel ("%"));
    }

    // A stereo width from 0 % to 200 %, shown with a % sign. The DSP takes a factor (0 to 2); ParameterCache divides by 100.
    std::unique_ptr<juce::AudioParameterFloat> makeWidthParameter (const char* identifier, const char* name,
                                                                   float defaultPercent)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f),
                                                            defaultPercent,
                                                            juce::AudioParameterFloatAttributes().withLabel ("%"));
    }

    // A number between two limits, in steps of the given size, with a unit label. Digital Bits and Sample Rate use it.
    std::unique_ptr<juce::AudioParameterFloat> makeRangeParameter (const char* identifier, const char* name,
                                                                   float minValue, float maxValue, float step,
                                                                   float defaultValue, const char* unit)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (minValue, maxValue, step),
                                                            defaultValue,
                                                            juce::AudioParameterFloatAttributes().withLabel (unit));
    }

    // A cutoff from 20 Hz to 20 kHz. The skew puts 1 kHz in the middle of the knob's travel.
    std::unique_ptr<juce::AudioParameterFloat> makeFrequencyParameter (const char* identifier, const char* name,
                                                                       float defaultHz)
    {
        juce::NormalisableRange<float> range (20.0f, 20000.0f);
        range.setSkewForCentre (1000.0f);

        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name, range, defaultHz,
                                                            juce::AudioParameterFloatAttributes().withLabel ("Hz"));
    }

    // A cut frequency between two limits in Hz. The skew puts the geometric middle of the range at the knob's centre.
    std::unique_ptr<juce::AudioParameterFloat> makeCutParameter (const char* identifier, const char* name,
                                                                 float minHz, float maxHz, float defaultHz)
    {
        juce::NormalisableRange<float> range (minHz, maxHz);
        range.setSkewForCentre (std::sqrt (minHz * maxHz));

        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name, range, defaultHz,
                                                            juce::AudioParameterFloatAttributes().withLabel ("Hz"));
    }

    // A time in milliseconds between two limits. The skew puts the geometric middle of the range at the knob's centre, so the short
    // times have room on the knob.
    std::unique_ptr<juce::AudioParameterFloat> makeMillisecondsParameter (const char* identifier, const char* name,
                                                                          float minMs, float maxMs, float defaultMs)
    {
        juce::NormalisableRange<float> range (minMs, maxMs);
        range.setSkewForCentre (std::sqrt (minMs * maxMs));

        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name, range, defaultMs,
                                                            juce::AudioParameterFloatAttributes().withLabel ("ms"));
    }
}

constexpr const char* const vinylRpmNames[] = { "33 RPM", "45 RPM", "78 RPM" };

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Input and output stages (phase 2a).
    layout.add (makeGainParameter (id::inputGain, "Input Gain"));
    layout.add (makeGainParameter (id::outputGain, "Output Gain"));

    // Noise generator (phase 2b). Defaults are the screenshot values; the owner confirms them (Docs/PARAMETERS.md).
    layout.add (makeToggleParameter (id::noiseOn, "Noise On", false));
    layout.add (makeChoiceParameter (id::noiseType, "Noise Type", toStringArray (noiseTypeNames), 0));
    layout.add (makeChoiceParameter (id::noiseRouting, "Noise Routing", toStringArray (noiseRoutingNames), 0));
    layout.add (makePercentParameter (id::noiseAmount, "Noise Amount", 50.0f));
    layout.add (makePercentParameter (id::noiseTone, "Noise Tone", 50.0f));
    layout.add (makeFrequencyParameter (id::noiseHighCut, "Noise High Cut", 20000.0f));
    layout.add (makeFrequencyParameter (id::noiseLowCut, "Noise Low Cut", 20.0f));
    layout.add (makePercentParameter (id::noiseStereo, "Noise Stereo", 100.0f));
    layout.add (makePercentParameter (id::noiseFollow, "Noise Follow", 0.0f));
    layout.add (makePercentParameter (id::noiseDucking, "Noise Ducking", 0.0f));
    layout.add (makePercentParameter (id::noiseTexture, "Noise Texture", 50.0f));
    layout.add (makePercentParameter (id::noiseRandom, "Noise Random", 50.0f));

    // Saturation (phase 2c). Defaults are the screenshot values; Bias is bipolar and the Drive range is proposed.
    layout.add (makeToggleParameter (id::satOn, "Saturation On", false));
    layout.add (makeChoiceParameter (id::satType, "Saturation Type", toStringArray (saturationTypeNames), 0));
    layout.add (makeToggleParameter (id::satBoost, "Saturation Boost", false));
    layout.add (makeDecibelParameter (id::satDrive, "Saturation Drive", 0.0f, 24.0f, 6.0f));
    layout.add (makePercentParameter (id::satAmount, "Saturation Amount", 50.0f));
    layout.add (makePercentParameter (id::satTone, "Saturation Tone", 50.0f));
    layout.add (makeBipolarPercentParameter (id::satBias, "Saturation Bias", 0.0f));
    layout.add (makePercentParameter (id::satHarmonics, "Saturation Harmonics", 30.0f));
    layout.add (makePercentParameter (id::satMix, "Saturation Mix", 100.0f));
    layout.add (makeGainParameter (id::satOutput, "Saturation Output"));

    // Digital degradation (phase 2d). The defaults and ranges are the proposals in Docs/PARAMETERS.md.
    layout.add (makeToggleParameter (id::digitalOn, "Digital On", false));
    layout.add (makeChoiceParameter (id::digitalInterp, "Digital Interp", toStringArray (digitalInterpNames), 0));
    layout.add (makePercentParameter (id::digitalAmount, "Digital Amount", 50.0f));
    layout.add (makeRangeParameter (id::digitalBits, "Digital Bits", 1.0f, 16.0f, 1.0f, 16.0f, "bit"));
    layout.add (makeRangeParameter (id::digitalRate, "Digital Sample Rate", 1.0f, 48.0f, 0.1f, 48.0f, "kHz"));
    // Crush starts at 100 % (Phase 7, was 0 %), so Bits works on its own. At 16 bits the module passes the signal unchanged.
    layout.add (makePercentParameter (id::digitalCrush, "Digital Crush", 100.0f));
    layout.add (makePercentParameter (id::digitalJitter, "Digital Jitter", 0.0f));
    layout.add (makePercentParameter (id::digitalNoise, "Digital Noise", 0.0f));
    layout.add (makePercentParameter (id::digitalTone, "Digital Tone", 50.0f));
    layout.add (makePercentParameter (id::digitalArtifacts, "Digital Artifacts", 0.0f));
    layout.add (makePercentParameter (id::digitalMix, "Digital Mix", 100.0f));

    // Codec (phase 2d).
    layout.add (makeToggleParameter (id::codecOn, "Codec On", false));
    layout.add (makePercentParameter (id::codecAmount, "Codec Amount", 50.0f));
    // Bandwidth starts at 60 % (Phase 7, was 100 %), so the codec is heard as soon as it is switched on.
    layout.add (makePercentParameter (id::codecBandwidth, "Codec Bandwidth", 60.0f));
    layout.add (makePercentParameter (id::codecSmear, "Codec Smear", 0.0f));
    layout.add (makePercentParameter (id::codecMix, "Codec Mix", 100.0f));

    // Tape preamp (phase 3a). Drive is 0 to 24 dB, as in the saturation module, and Output is +-24 dB (both proposed).
    layout.add (makeToggleParameter (id::preampOn, "Preamp On", false));
    layout.add (makeToggleParameter (id::preampInputBoost, "Preamp Input Boost", false));
    layout.add (makeDecibelParameter (id::preampDrive, "Preamp Drive", 0.0f, 24.0f, 6.0f));
    layout.add (makePercentParameter (id::preampTone, "Preamp Tone", 50.0f));
    layout.add (makePercentParameter (id::preampSaturation, "Preamp Saturation", 50.0f));
    layout.add (makePercentParameter (id::preampNoise, "Preamp Noise", 0.0f));
    layout.add (makeGainParameter (id::preampOutput, "Preamp Output"));

    // Tape wear (phase 3a).
    layout.add (makeToggleParameter (id::wearOn, "Wear On", false));
    layout.add (makePercentParameter (id::wearAmount, "Wear Amount", 50.0f));
    layout.add (makePercentParameter (id::wearFreqLoss, "Wear Frequency Loss", 50.0f));
    layout.add (makePercentParameter (id::wearDropouts, "Wear Dropouts", 30.0f));
    layout.add (makePercentParameter (id::wearLevelVar, "Wear Level Variation", 30.0f));
    layout.add (makePercentParameter (id::wearTapeAge, "Wear Tape Age", 30.0f));

    // Tape mechanics (phase 3a).
    layout.add (makeToggleParameter (id::mechanicsOn, "Mechanics On", false));
    layout.add (makePercentParameter (id::mechanicsAmount, "Mechanics Amount", 30.0f));
    layout.add (makePercentParameter (id::mechanicsMotor, "Mechanics Motor", 50.0f));
    layout.add (makePercentParameter (id::mechanicsIntensity, "Mechanics Intensity", 50.0f));
    layout.add (makePercentParameter (id::mechanicsRandom, "Mechanics Random", 50.0f));

    // Wow and flutter (phase 3b). Defaults are the screenshot values. The Rate and Tempo ranges are proposed.
    layout.add (makeToggleParameter (id::wowFlutterOn, "Wow Flutter On", false));
    layout.add (makeToggleParameter (id::wowFlutterSync, "Wow Flutter Sync", false));
    layout.add (makeChoiceParameter (id::wowFlutterLength, "Wow Flutter Length", toStringArray (wowFlutterLengthNames), 1));
    layout.add (makePercentParameter (id::wowFlutterWow, "Wow Amount", 50.0f));
    layout.add (makePercentParameter (id::wowFlutterFlutter, "Flutter Amount", 30.0f));
    layout.add (makeRangeParameter (id::wowFlutterRate, "Flutter Rate", 1.0f, 20.0f, 0.1f, 9.0f, "Hz"));
    layout.add (makePercentParameter (id::wowFlutterRandom, "Wow Flutter Randomness", 50.0f));
    layout.add (makeRangeParameter (id::wowFlutterTempo, "Wow Flutter Tempo", 20.0f, 300.0f, 0.1f, 120.0f, "BPM"));

    // Stereo (phase 3b). Width is 0 to 200 % and Correlation 0 to 100 % (both proposed).
    layout.add (makeToggleParameter (id::stereoOn, "Stereo On", false));
    layout.add (makeWidthParameter (id::stereoWidth, "Stereo Width", 100.0f));
    layout.add (makePercentParameter (id::stereoCorrelation, "Stereo Correlation", 100.0f));

    // Global controls (phase 3b).
    layout.add (makeWidthParameter (id::globalStereoWidth, "Global Stereo Width", 100.0f));
    layout.add (makePercentParameter (id::analogDrift, "Analog Drift", 0.0f));

    // Tape stop (phase 3c).
    layout.add (makeToggleParameter (id::tapeStopOn, "Tape Stop On", false));
    layout.add (makeChoiceParameter (id::tapeStopLength, "Tape Stop Length", toStringArray (tapeStopLengthNames), 3));

    // Magnetic / loss (phase 4a). The defaults are the shown values in Docs/PARAMETERS.md. The ranges are the percentages.
    layout.add (makeToggleParameter (id::magneticLossOn, "Magnetic Loss On", false));
    layout.add (makePercentParameter (id::magneticLossWear, "Magnetic Loss Wear", 30.0f));
    layout.add (makePercentParameter (id::magneticLossDropout, "Magnetic Loss Dropout", 30.0f));
    layout.add (makePercentParameter (id::magneticLossLoss, "Magnetic Loss Loss", 30.0f));
    layout.add (makePercentParameter (id::magneticLossDegrade, "Magnetic Loss Degrade", 30.0f));
    layout.add (makePercentParameter (id::magneticLossRandom, "Magnetic Loss Randomness", 50.0f));
    layout.add (makePercentParameter (id::magneticLossVolume, "Magnetic Loss Volume", 30.0f));
    layout.add (makePercentParameter (id::magneticLossHfLoss, "Magnetic Loss HF Loss", 20.0f));
    layout.add (makePercentParameter (id::magneticLossIntensity, "Magnetic Loss Intensity", 50.0f));

    // Tape filter (phase 4a). The cutoffs are the proposed ranges (20 Hz to 20 kHz), and Tilt is -100 to +100 (proposed).
    layout.add (makeToggleParameter (id::tapeFilterOn, "Tape Filter On", false));
    layout.add (makeFrequencyParameter (id::tapeFilterLowPass, "Tape Filter Low Pass", 20000.0f));
    layout.add (makeFrequencyParameter (id::tapeFilterHighPass, "Tape Filter High Pass", 20.0f));
    layout.add (makePercentParameter (id::tapeFilterResonance, "Tape Filter Resonance", 0.0f));
    layout.add (makeBipolarPercentParameter (id::tapeFilterTilt, "Tape Filter Tilt", 0.0f));

    // Space (phase 4b). The defaults are the shown values in Docs/PARAMETERS.md. The pre-delay range and the width are proposed.
    layout.add (makeToggleParameter (id::spaceOn, "Space On", false));
    layout.add (makeChoiceParameter (id::spaceType, "Space Type", toStringArray (spaceTypeNames), 1));
    layout.add (makePercentParameter (id::spaceSize, "Space Size", 50.0f));
    layout.add (makePercentParameter (id::spaceDecay, "Space Decay", 50.0f));
    layout.add (makeRangeParameter (id::spacePreDelay, "Space Pre-Delay", 0.0f, 250.0f, 0.1f, 10.0f, "ms"));
    layout.add (makePercentParameter (id::spaceDamping, "Space Damping", 40.0f));
    layout.add (makePercentParameter (id::spaceDiffusion, "Space Diffusion", 70.0f));
    layout.add (makePercentParameter (id::spaceTone, "Space Tone", 50.0f));
    layout.add (makeWidthParameter (id::spaceWidth, "Space Width", 100.0f));
    layout.add (makePercentParameter (id::spaceWet, "Space Wet", 30.0f));
    layout.add (makePercentParameter (id::spaceDry, "Space Dry", 100.0f));
    layout.add (makePercentParameter (id::spaceDucking, "Space Ducking", 0.0f));

    // Delay (phase 4d): the tape and vintage echo, after the magnetic loss and before the space. Its defaults keep it off, so a
    // sound that does not use it does not change.
    layout.add (makeToggleParameter (id::delayOn, "Delay On", false));
    layout.add (makeChoiceParameter (id::delayType, "Delay Type", toStringArray (delayTypeNames), 0));
    layout.add (makeRangeParameter (id::delayTime, "Delay Time", 20.0f, 1000.0f, 0.1f, 320.0f, "ms"));
    layout.add (makeToggleParameter (id::delaySync, "Delay Sync", false));
    layout.add (makeChoiceParameter (id::delayDivision, "Delay Division", toStringArray (delayDivisionNames), 3));
    layout.add (makePercentParameter (id::delayFeedback, "Delay Feedback", 35.0f));
    layout.add (makePercentParameter (id::delayTone, "Delay Tone", 60.0f));
    layout.add (makePercentParameter (id::delayWobble, "Delay Wobble", 20.0f));
    layout.add (makePercentParameter (id::delayDrive, "Delay Drive", 25.0f));
    layout.add (makePercentParameter (id::delayMix, "Delay Mix", 35.0f));

    // Tape compressor (phase 4e): after the tape filter, before the master section. Its defaults keep it off, so a sound that does not
    // use it does not change. The ratio runs from 1:1 (no compression) to 10:1; the times run on a skewed scale.
    layout.add (makeToggleParameter (id::compOn, "Compressor On", false));
    layout.add (makeChoiceParameter (id::compDetector, "Compressor Detector", toStringArray (compressorDetectorNames), 0));
    layout.add (makeDecibelParameter (id::compThreshold, "Compressor Threshold", -40.0f, 0.0f, -18.0f));
    layout.add (makeRangeParameter (id::compRatio, "Compressor Ratio", 1.0f, 10.0f, 0.01f, 4.0f, ":1"));
    layout.add (makeMillisecondsParameter (id::compAttack, "Compressor Attack", 0.5f, 100.0f, 10.0f));
    layout.add (makeMillisecondsParameter (id::compRelease, "Compressor Release", 20.0f, 1000.0f, 200.0f));
    layout.add (makeDecibelParameter (id::compKnee, "Compressor Knee", 0.0f, 12.0f, 6.0f));
    layout.add (makeDecibelParameter (id::compMakeup, "Compressor Makeup", 0.0f, 24.0f, 0.0f));
    layout.add (makePercentParameter (id::compDrive, "Compressor Drive", 20.0f));
    layout.add (makePercentParameter (id::compMix, "Compressor Mix", 100.0f));

    // Master section (phase 4c). Output Protection is on by default. The cut ranges are proposed (Docs/PARAMETERS.md).
    layout.add (makeToggleParameter (id::masterProtection, "Output Protection", true));
    layout.add (makePercentParameter (id::masterDrive, "Global Drive", 0.0f));
    layout.add (makePercentParameter (id::masterTone, "Global Tone", 50.0f));
    layout.add (makeCutParameter (id::masterLowCut, "Master Low Cut", 20.0f, 2000.0f, 20.0f));
    layout.add (makeCutParameter (id::masterHighCut, "Master High Cut", 1000.0f, 20000.0f, 20000.0f));

    // Global controls (phase 4c). Magnitude and Dry/Wet are percentages; Bypass is last.
    layout.add (makePercentParameter (id::magnitude, "Magnitude", 100.0f));
    layout.add (makePercentParameter (id::dryWet, "Dry/Wet", 100.0f));
    layout.add (makeToggleParameter (id::bypass, "Bypass", false));

    // Vinyl section (phase 5). The surface controls run from 0 to 1, as in the specification, and are off at their
    // defaults, so a preset saved before this section loads with the section off.
    layout.add (makeRangeParameter (id::vinylMechNoise, "Vinyl Mech Noise", 0.0f, 1.0f, 0.001f, 0.0f, ""));
    layout.add (makeRangeParameter (id::vinylElecNoise, "Vinyl Elec Noise", 0.0f, 1.0f, 0.001f, 0.0f, ""));
    layout.add (makeRangeParameter (id::vinylWear, "Vinyl Wear", 0.0f, 1.0f, 0.001f, 0.0f, ""));
    layout.add (makeRangeParameter (id::vinylDust, "Vinyl Dust", 0.0f, 1.0f, 0.001f, 0.0f, ""));
    layout.add (makeRangeParameter (id::vinylScratch, "Vinyl Scratch", 0.0f, 1.0f, 0.001f, 0.0f, ""));
    layout.add (makeRangeParameter (id::vinylWarp, "Vinyl Warp", 0.0f, 1.0f, 0.001f, 0.0f, ""));
    layout.add (std::make_unique<juce::AudioParameterInt> (makeID (id::vinylYear), "Vinyl Year", 1920, 2020, 2020));
    layout.add (makeChoiceParameter (id::vinylRPM, "Vinyl RPM", toStringArray (vinylRpmNames), 0));
    layout.add (makeRangeParameter (id::vinylSpinDown, "Vinyl Spin Down", 0.0f, 1.0f, 1.0f, 0.0f, ""));
    layout.add (makeChoiceParameter (id::vinylSpinLength, "Vinyl Spin Length", toStringArray (tapeStopLengthNames), 2));
    layout.add (makeRangeParameter (id::vinylStereo, "Vinyl Stereo", 0.0f, 1.0f, 0.001f, 0.0f, ""));
    layout.add (makeDecibelParameter (id::vinylInGain, "Vinyl In Gain", -24.0f, 24.0f, 0.0f));
    layout.add (makeDecibelParameter (id::vinylOutGain, "Vinyl Out Gain", -24.0f, 24.0f, 0.0f));

    // Envelope follower (phase 5): the depth, from 0 to 1, with which the input level ducks the wet signal and the noise.
    layout.add (makeRangeParameter (id::envFollowAmount, "Envelope Follow Amount", 0.0f, 1.0f, 0.001f, 0.0f, ""));

    return layout;
}

} // namespace hordak::params
