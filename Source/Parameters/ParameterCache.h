#pragma once

#include <JuceHeader.h>
#include "../DSP/SignalChain.h"

namespace hordak::params
{

//==============================================================================
// Raw pointers to the parameter values. processBlock reads them without locks or
// lookups. bind() runs once, in the processor constructor.
class ParameterCache
{
public:
    void bind (juce::AudioProcessorValueTreeState& apvts);

    // Real-time safe. Leaves the settings alone until bind() has run.
    void read (dsp::SignalSettings& settings) const noexcept;

private:
    bool bound = false;

    // Input and output stages (phase 2a).
    std::atomic<float>* inputGain = nullptr;
    std::atomic<float>* outputGain = nullptr;

    // Noise generator (phase 2b).
    std::atomic<float>* noiseOn = nullptr;
    std::atomic<float>* noiseType = nullptr;
    std::atomic<float>* noiseRouting = nullptr;
    std::atomic<float>* noiseAmount = nullptr;
    std::atomic<float>* noiseTone = nullptr;
    std::atomic<float>* noiseHighCut = nullptr;
    std::atomic<float>* noiseLowCut = nullptr;
    std::atomic<float>* noiseStereo = nullptr;
    std::atomic<float>* noiseFollow = nullptr;
    std::atomic<float>* noiseDucking = nullptr;
    std::atomic<float>* noiseTexture = nullptr;
    std::atomic<float>* noiseRandom = nullptr;

    // Saturation (phase 2c).
    std::atomic<float>* satOn = nullptr;
    std::atomic<float>* satType = nullptr;
    std::atomic<float>* satBoost = nullptr;
    std::atomic<float>* satDrive = nullptr;
    std::atomic<float>* satAmount = nullptr;
    std::atomic<float>* satTone = nullptr;
    std::atomic<float>* satBias = nullptr;
    std::atomic<float>* satHarmonics = nullptr;
    std::atomic<float>* satMix = nullptr;
    std::atomic<float>* satOutput = nullptr;

    // Digital degradation (phase 2d).
    std::atomic<float>* digitalOn = nullptr;
    std::atomic<float>* digitalInterp = nullptr;
    std::atomic<float>* digitalAmount = nullptr;
    std::atomic<float>* digitalBits = nullptr;
    std::atomic<float>* digitalRate = nullptr;
    std::atomic<float>* digitalCrush = nullptr;
    std::atomic<float>* digitalJitter = nullptr;
    std::atomic<float>* digitalNoise = nullptr;
    std::atomic<float>* digitalTone = nullptr;
    std::atomic<float>* digitalArtifacts = nullptr;
    std::atomic<float>* digitalMix = nullptr;

    // Codec (phase 2d).
    std::atomic<float>* codecOn = nullptr;
    std::atomic<float>* codecAmount = nullptr;
    std::atomic<float>* codecBandwidth = nullptr;
    std::atomic<float>* codecSmear = nullptr;
    std::atomic<float>* codecMix = nullptr;

    // Tape preamp (phase 3a).
    std::atomic<float>* preampOn = nullptr;
    std::atomic<float>* preampInputBoost = nullptr;
    std::atomic<float>* preampDrive = nullptr;
    std::atomic<float>* preampTone = nullptr;
    std::atomic<float>* preampSaturation = nullptr;
    std::atomic<float>* preampNoise = nullptr;
    std::atomic<float>* preampOutput = nullptr;

    // Tape wear (phase 3a).
    std::atomic<float>* wearOn = nullptr;
    std::atomic<float>* wearAmount = nullptr;
    std::atomic<float>* wearFreqLoss = nullptr;
    std::atomic<float>* wearDropouts = nullptr;
    std::atomic<float>* wearLevelVar = nullptr;
    std::atomic<float>* wearTapeAge = nullptr;

    // Tape mechanics (phase 3a).
    std::atomic<float>* mechanicsOn = nullptr;
    std::atomic<float>* mechanicsAmount = nullptr;
    std::atomic<float>* mechanicsMotor = nullptr;
    std::atomic<float>* mechanicsIntensity = nullptr;
    std::atomic<float>* mechanicsRandom = nullptr;

    // Wow and flutter (phase 3b).
    std::atomic<float>* wowFlutterOn = nullptr;
    std::atomic<float>* wowFlutterSync = nullptr;
    std::atomic<float>* wowFlutterLength = nullptr;
    std::atomic<float>* wowFlutterWow = nullptr;
    std::atomic<float>* wowFlutterFlutter = nullptr;
    std::atomic<float>* wowFlutterRate = nullptr;
    std::atomic<float>* wowFlutterRandom = nullptr;
    std::atomic<float>* wowFlutterTempo = nullptr;

    // Stereo and the global controls (phase 3b).
    std::atomic<float>* stereoOn = nullptr;
    std::atomic<float>* stereoWidth = nullptr;
    std::atomic<float>* stereoCorrelation = nullptr;
    std::atomic<float>* globalStereoWidth = nullptr;
    std::atomic<float>* analogDrift = nullptr;

    // Tape stop (phase 3c).
    std::atomic<float>* tapeStopOn = nullptr;
    std::atomic<float>* tapeStopLength = nullptr;

    // Magnetic / loss (phase 4a).
    std::atomic<float>* magneticLossOn = nullptr;
    std::atomic<float>* magneticLossWear = nullptr;
    std::atomic<float>* magneticLossDropout = nullptr;
    std::atomic<float>* magneticLossLoss = nullptr;
    std::atomic<float>* magneticLossDegrade = nullptr;
    std::atomic<float>* magneticLossRandom = nullptr;
    std::atomic<float>* magneticLossVolume = nullptr;
    std::atomic<float>* magneticLossHfLoss = nullptr;
    std::atomic<float>* magneticLossIntensity = nullptr;

    // Tape filter (phase 4a).
    std::atomic<float>* tapeFilterOn = nullptr;
    std::atomic<float>* tapeFilterLowPass = nullptr;
    std::atomic<float>* tapeFilterHighPass = nullptr;
    std::atomic<float>* tapeFilterResonance = nullptr;
    std::atomic<float>* tapeFilterTilt = nullptr;

    // Space (phase 4b).
    std::atomic<float>* spaceOn = nullptr;
    std::atomic<float>* spaceType = nullptr;
    std::atomic<float>* spaceSize = nullptr;
    std::atomic<float>* spaceDecay = nullptr;
    std::atomic<float>* spacePreDelay = nullptr;
    std::atomic<float>* spaceDamping = nullptr;
    std::atomic<float>* spaceDiffusion = nullptr;
    std::atomic<float>* spaceTone = nullptr;
    std::atomic<float>* spaceWidth = nullptr;
    std::atomic<float>* spaceWet = nullptr;
    std::atomic<float>* spaceDry = nullptr;
    std::atomic<float>* spaceDucking = nullptr;
    // Delay (phase 4d).
    std::atomic<float>* delayOn = nullptr;
    std::atomic<float>* delayType = nullptr;
    std::atomic<float>* delayTime = nullptr;
    std::atomic<float>* delaySync = nullptr;
    std::atomic<float>* delayDivision = nullptr;
    std::atomic<float>* delayFeedback = nullptr;
    std::atomic<float>* delayTone = nullptr;
    std::atomic<float>* delayWobble = nullptr;
    std::atomic<float>* delayDrive = nullptr;
    std::atomic<float>* delayMix = nullptr;

    // Tape compressor (phase 4e).
    std::atomic<float>* compOn = nullptr;
    std::atomic<float>* compDetector = nullptr;
    std::atomic<float>* compThreshold = nullptr;
    std::atomic<float>* compRatio = nullptr;
    std::atomic<float>* compAttack = nullptr;
    std::atomic<float>* compRelease = nullptr;
    std::atomic<float>* compKnee = nullptr;
    std::atomic<float>* compMakeup = nullptr;
    std::atomic<float>* compDrive = nullptr;
    std::atomic<float>* compMix = nullptr;

    // Master section (phase 4c).
    std::atomic<float>* masterProtection = nullptr;
    std::atomic<float>* masterDrive = nullptr;
    std::atomic<float>* masterTone = nullptr;
    std::atomic<float>* masterLowCut = nullptr;
    std::atomic<float>* masterHighCut = nullptr;

    // Global controls (phase 4c).
    std::atomic<float>* magnitude = nullptr;
    std::atomic<float>* dryWet = nullptr;
    std::atomic<float>* bypass = nullptr;

    // Vinyl section (phase 5). The RPM is an index into its choices; the year and the gains are read in their own units.
    std::atomic<float>* vinylMechNoise = nullptr;
    std::atomic<float>* vinylElecNoise = nullptr;
    std::atomic<float>* vinylWear = nullptr;
    std::atomic<float>* vinylDust = nullptr;
    std::atomic<float>* vinylScratch = nullptr;
    std::atomic<float>* vinylWarp = nullptr;
    std::atomic<float>* vinylYear = nullptr;
    std::atomic<float>* vinylRPM = nullptr;
    std::atomic<float>* vinylSpinDown = nullptr;
    std::atomic<float>* vinylSpinLength = nullptr;
    std::atomic<float>* vinylStereo = nullptr;
    std::atomic<float>* vinylInGain = nullptr;
    std::atomic<float>* vinylOutGain = nullptr;

    // Envelope follower (phase 5).
    std::atomic<float>* envFollowAmount = nullptr;
};

} // namespace hordak::params
