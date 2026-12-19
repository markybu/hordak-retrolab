#pragma once

// Parameter identifiers. A saved preset or host automation refers to these strings,
// so changing one later breaks recall. Add new IDs at the end of their group.
//
// Note: the IDs of the earlier repository are not available. This list is new, so
// sessions saved with the earlier version do not restore their values (see NEXT_STEPS.md).
namespace hordak::params::id
{
    // Input and output stages (phase 2a).
    inline constexpr const char* inputGain  = "inputGain";
    inline constexpr const char* outputGain = "outputGain";

    // Noise generator (phase 2b). Module ON first, then the controls in screenshot order.
    inline constexpr const char* noiseOn       = "noiseOn";
    inline constexpr const char* noiseType     = "noiseType";
    inline constexpr const char* noiseRouting  = "noiseRouting";
    inline constexpr const char* noiseAmount   = "noiseAmount";
    inline constexpr const char* noiseTone     = "noiseTone";
    inline constexpr const char* noiseHighCut  = "noiseHighCut";
    inline constexpr const char* noiseLowCut   = "noiseLowCut";
    inline constexpr const char* noiseStereo   = "noiseStereo";
    inline constexpr const char* noiseFollow   = "noiseFollow";
    inline constexpr const char* noiseDucking  = "noiseDucking";
    inline constexpr const char* noiseTexture  = "noiseTexture";
    inline constexpr const char* noiseRandom   = "noiseRandom";

    // Saturation (phase 2c). Module ON first, then the controls in screenshot order.
    inline constexpr const char* satOn        = "satOn";
    inline constexpr const char* satType      = "satType";
    inline constexpr const char* satBoost     = "satBoost";
    inline constexpr const char* satDrive     = "satDrive";
    inline constexpr const char* satAmount    = "satAmount";
    inline constexpr const char* satTone      = "satTone";
    inline constexpr const char* satBias      = "satBias";
    inline constexpr const char* satHarmonics = "satHarmonics";
    inline constexpr const char* satMix       = "satMix";
    inline constexpr const char* satOutput    = "satOutput";

    // Digital degradation (phase 2d). Module ON first, then the controls in the order of Docs/PARAMETERS.md.
    inline constexpr const char* digitalOn        = "digitalOn";
    inline constexpr const char* digitalInterp    = "digitalInterp";
    inline constexpr const char* digitalAmount    = "digitalAmount";
    inline constexpr const char* digitalBits      = "digitalBits";
    inline constexpr const char* digitalRate      = "digitalRate";
    inline constexpr const char* digitalCrush     = "digitalCrush";
    inline constexpr const char* digitalJitter    = "digitalJitter";
    inline constexpr const char* digitalNoise     = "digitalNoise";
    inline constexpr const char* digitalTone      = "digitalTone";
    inline constexpr const char* digitalArtifacts = "digitalArtifacts";
    inline constexpr const char* digitalMix       = "digitalMix";

    // Codec (phase 2d). Module ON first, then the controls.
    inline constexpr const char* codecOn        = "codecOn";
    inline constexpr const char* codecAmount    = "codecAmount";
    inline constexpr const char* codecBandwidth = "codecBandwidth";
    inline constexpr const char* codecSmear     = "codecSmear";
    inline constexpr const char* codecMix       = "codecMix";

    // Tape preamp (phase 3a). Module ON first, then the controls in the order of Docs/PARAMETERS.md.
    inline constexpr const char* preampOn         = "preampOn";
    inline constexpr const char* preampInputBoost = "preampInputBoost";
    inline constexpr const char* preampDrive      = "preampDrive";
    inline constexpr const char* preampTone       = "preampTone";
    inline constexpr const char* preampSaturation = "preampSaturation";
    inline constexpr const char* preampNoise      = "preampNoise";
    inline constexpr const char* preampOutput     = "preampOutput";

    // Tape wear (phase 3a).
    inline constexpr const char* wearOn       = "wearOn";
    inline constexpr const char* wearAmount   = "wearAmount";
    inline constexpr const char* wearFreqLoss = "wearFreqLoss";
    inline constexpr const char* wearDropouts = "wearDropouts";
    inline constexpr const char* wearLevelVar = "wearLevelVar";
    inline constexpr const char* wearTapeAge  = "wearTapeAge";

    // Tape mechanics (phase 3a).
    inline constexpr const char* mechanicsOn        = "mechanicsOn";
    inline constexpr const char* mechanicsAmount    = "mechanicsAmount";
    inline constexpr const char* mechanicsMotor     = "mechanicsMotor";
    inline constexpr const char* mechanicsIntensity = "mechanicsIntensity";
    inline constexpr const char* mechanicsRandom    = "mechanicsRandom";

    // Wow and flutter (phase 3b). Module ON first, then the controls in the order of Docs/PARAMETERS.md.
    inline constexpr const char* wowFlutterOn      = "wowFlutterOn";
    inline constexpr const char* wowFlutterSync    = "wowFlutterSync";
    inline constexpr const char* wowFlutterLength  = "wowFlutterLength";
    inline constexpr const char* wowFlutterWow     = "wowFlutterWow";
    inline constexpr const char* wowFlutterFlutter = "wowFlutterFlutter";
    inline constexpr const char* wowFlutterRate    = "wowFlutterRate";
    inline constexpr const char* wowFlutterRandom  = "wowFlutterRandom";
    inline constexpr const char* wowFlutterTempo   = "wowFlutterTempo";

    // Stereo (phase 3b). Module ON first, then Width and Correlation.
    inline constexpr const char* stereoOn          = "stereoOn";
    inline constexpr const char* stereoWidth       = "stereoWidth";
    inline constexpr const char* stereoCorrelation = "stereoCorrelation";

    // Global controls (phase 3b).
    inline constexpr const char* globalStereoWidth = "globalStereoWidth";
    inline constexpr const char* analogDrift       = "analogDrift";

    // Tape stop (phase 3c). Module ON first, then Length.
    inline constexpr const char* tapeStopOn     = "tapeStopOn";
    inline constexpr const char* tapeStopLength = "tapeStopLength";

    // Magnetic / loss (phase 4a). Module ON first, then the controls in the order of Docs/PARAMETERS.md.
    inline constexpr const char* magneticLossOn        = "magneticLossOn";
    inline constexpr const char* magneticLossWear      = "magneticLossWear";
    inline constexpr const char* magneticLossDropout   = "magneticLossDropout";
    inline constexpr const char* magneticLossLoss      = "magneticLossLoss";
    inline constexpr const char* magneticLossDegrade   = "magneticLossDegrade";
    inline constexpr const char* magneticLossRandom    = "magneticLossRandom";
    inline constexpr const char* magneticLossVolume    = "magneticLossVolume";
    inline constexpr const char* magneticLossHfLoss    = "magneticLossHfLoss";
    inline constexpr const char* magneticLossIntensity = "magneticLossIntensity";

    // Tape filter (phase 4a). Module ON first, then Low Pass, High Pass, Resonance and Tilt.
    inline constexpr const char* tapeFilterOn        = "tapeFilterOn";
    inline constexpr const char* tapeFilterLowPass   = "tapeFilterLowPass";
    inline constexpr const char* tapeFilterHighPass  = "tapeFilterHighPass";
    inline constexpr const char* tapeFilterResonance = "tapeFilterResonance";
    inline constexpr const char* tapeFilterTilt      = "tapeFilterTilt";

    // Space (phase 4b). Module ON first, then Type, Size, Decay, Pre-delay, Damping, Diffusion, Tone, Width, Wet, Dry and
    // Ducking, in the order of Docs/PARAMETERS.md.
    inline constexpr const char* spaceOn        = "spaceOn";
    inline constexpr const char* spaceType      = "spaceType";
    inline constexpr const char* spaceSize      = "spaceSize";
    inline constexpr const char* spaceDecay     = "spaceDecay";
    inline constexpr const char* spacePreDelay  = "spacePreDelay";
    inline constexpr const char* spaceDamping   = "spaceDamping";
    inline constexpr const char* spaceDiffusion = "spaceDiffusion";
    inline constexpr const char* spaceTone      = "spaceTone";
    inline constexpr const char* spaceWidth     = "spaceWidth";
    inline constexpr const char* spaceWet       = "spaceWet";
    inline constexpr const char* spaceDry       = "spaceDry";
    inline constexpr const char* spaceDucking   = "spaceDucking";

    // Delay (phase 4d): the tape and vintage echo. Module ON first, then Type, Time, Sync, Division, Feedback, Tone, Wobble, Drive
    // and Mix.
    inline constexpr const char* delayOn        = "delayOn";
    inline constexpr const char* delayType      = "delayType";
    inline constexpr const char* delayTime      = "delayTime";
    inline constexpr const char* delaySync      = "delaySync";
    inline constexpr const char* delayDivision  = "delayDivision";
    inline constexpr const char* delayFeedback  = "delayFeedback";
    inline constexpr const char* delayTone      = "delayTone";
    inline constexpr const char* delayWobble    = "delayWobble";
    inline constexpr const char* delayDrive     = "delayDrive";
    inline constexpr const char* delayMix       = "delayMix";

    // Tape compressor (phase 4e): Module ON first, then Detector, Threshold, Ratio, Attack, Release, Knee, Makeup, Drive and Mix.
    inline constexpr const char* compOn        = "compOn";
    inline constexpr const char* compDetector  = "compDetector";
    inline constexpr const char* compThreshold = "compThreshold";
    inline constexpr const char* compRatio     = "compRatio";
    inline constexpr const char* compAttack    = "compAttack";
    inline constexpr const char* compRelease   = "compRelease";
    inline constexpr const char* compKnee      = "compKnee";
    inline constexpr const char* compMakeup    = "compMakeup";
    inline constexpr const char* compDrive     = "compDrive";
    inline constexpr const char* compMix       = "compMix";

    // Master section (phase 4c): Output Protection, then Global Drive, Global Tone, Master Low Cut and Master High Cut.
    inline constexpr const char* masterProtection = "masterProtection";
    inline constexpr const char* masterDrive      = "masterDrive";
    inline constexpr const char* masterTone       = "masterTone";
    inline constexpr const char* masterLowCut     = "masterLowCut";
    inline constexpr const char* masterHighCut    = "masterHighCut";

    // Global controls (phase 4c): Magnitude, Dry/Wet and Bypass, in the order of Docs/PARAMETERS.md.
    inline constexpr const char* magnitude = "magnitude";
    inline constexpr const char* dryWet    = "dryWet";
    inline constexpr const char* bypass    = "bypass";

    // Vinyl section (phase 5): the surface, then the record and the playback, then the level.
    inline constexpr const char* vinylMechNoise = "vinylMechNoise";
    inline constexpr const char* vinylElecNoise = "vinylElecNoise";
    inline constexpr const char* vinylWear      = "vinylWear";
    inline constexpr const char* vinylDust      = "vinylDust";
    inline constexpr const char* vinylScratch   = "vinylScratch";
    inline constexpr const char* vinylWarp      = "vinylWarp";
    inline constexpr const char* vinylYear      = "vinylYear";
    inline constexpr const char* vinylRPM       = "vinylRPM";
    inline constexpr const char* vinylSpinDown  = "vinylSpinDown";
    inline constexpr const char* vinylSpinLength = "vinylSpinLength";
    inline constexpr const char* vinylStereo    = "vinylStereo";
    inline constexpr const char* vinylInGain    = "vinylInGain";
    inline constexpr const char* vinylOutGain   = "vinylOutGain";

    // Envelope follower (phase 5): how far the input level ducks the wet signal and the noise.
    inline constexpr const char* envFollowAmount = "envFollowAmount";
}
