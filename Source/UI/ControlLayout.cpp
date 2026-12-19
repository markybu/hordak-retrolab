#include "ControlLayout.h"

#include "../Parameters/ParameterIDs.h"

namespace hordak::ui
{

namespace
{
namespace id = hordak::params::id;
namespace dsp = hordak::dsp;

ControlSpec knob (const char* parameterId, const char* label, Format format)
{
    return { parameterId, ControlKind::knob, label, format, 1 };
}

ControlSpec combo (const char* parameterId, const char* label, int weight)
{
    return { parameterId, ControlKind::combo, label, Format::plain, weight };
}

ControlSpec toggle (const char* parameterId, const char* label, int weight)
{
    return { parameterId, ControlKind::toggle, label, Format::plain, weight };
}

ControlSpec trigger (const char* parameterId, const char* label, int weight)
{
    return { parameterId, ControlKind::trigger, label, Format::plain, weight };
}

// The row's shares add up to twelve at most (NOISE and SPACE), so that every module fits one unit of the rack.
const std::vector<PanelSpec>& modulesPanels()
{
    static const std::vector<PanelSpec> panels {
        { "NOISE", id::noiseOn, {
            combo (id::noiseType, "Type", 2), combo (id::noiseRouting, "Routing", 1),
            knob (id::noiseAmount, "Amount", Format::percent),
            knob (id::noiseTone, "Tone", Format::percent),
            knob (id::noiseHighCut, "High Cut", Format::hertz),
            knob (id::noiseLowCut, "Low Cut", Format::hertz),
            knob (id::noiseStereo, "Stereo", Format::percent),
            knob (id::noiseFollow, "Follow", Format::percent),
            knob (id::noiseDucking, "Ducking", Format::percent),
            knob (id::noiseTexture, "Texture", Format::percent),
            knob (id::noiseRandom, "Random", Format::percent) }, dsp::MeteredStage::noise },

        { "SATURATION", id::satOn, {
            combo (id::satType, "Type", 2), toggle (id::satBoost, "Boost", 1),
            knob (id::satDrive, "Drive", Format::decibel),
            knob (id::satAmount, "Amount", Format::percent),
            knob (id::satTone, "Tone", Format::percent),
            knob (id::satBias, "Bias", Format::percentBipolar),
            knob (id::satHarmonics, "Harmonics", Format::percent),
            knob (id::satMix, "Mix", Format::percent),
            knob (id::satOutput, "Output", Format::decibel) }, dsp::MeteredStage::saturation, true },

        { "DIGITAL", id::digitalOn, {
            combo (id::digitalInterp, "Interp", 1),
            knob (id::digitalAmount, "Amount", Format::percent),
            knob (id::digitalBits, "Bits", Format::bits),
            knob (id::digitalRate, "Rate", Format::kiloHertzRate),
            knob (id::digitalCrush, "Crush", Format::percent),
            knob (id::digitalJitter, "Jitter", Format::percent),
            knob (id::digitalNoise, "Noise", Format::percent),
            knob (id::digitalTone, "Tone", Format::percent),
            knob (id::digitalArtifacts, "Artifacts", Format::percent),
            knob (id::digitalMix, "Mix", Format::percent) }, dsp::MeteredStage::digital },

        { "CODEC", id::codecOn, {
            knob (id::codecAmount, "Amount", Format::percent),
            knob (id::codecBandwidth, "Bandwidth", Format::percent),
            knob (id::codecSmear, "Smear", Format::percent),
            knob (id::codecMix, "Mix", Format::percent) }, dsp::MeteredStage::codec },

        { "PREAMP", id::preampOn, {
            toggle (id::preampInputBoost, "Input Boost", 1),
            knob (id::preampDrive, "Drive", Format::decibel),
            knob (id::preampTone, "Tone", Format::percent),
            knob (id::preampSaturation, "Saturation", Format::percent),
            knob (id::preampNoise, "Noise", Format::percent),
            knob (id::preampOutput, "Output", Format::decibel) }, dsp::MeteredStage::preamp, true },

        { "SPACE", id::spaceOn, {
            combo (id::spaceType, "Type", 2),
            knob (id::spaceSize, "Size", Format::percent),
            knob (id::spaceDecay, "Decay", Format::percent),
            knob (id::spacePreDelay, "Pre-delay", Format::milliseconds),
            knob (id::spaceDamping, "Damping", Format::percent),
            knob (id::spaceDiffusion, "Diffusion", Format::percent),
            knob (id::spaceTone, "Tone", Format::percent),
            knob (id::spaceWidth, "Width", Format::percent),
            knob (id::spaceWet, "Wet", Format::percent),
            knob (id::spaceDry, "Dry", Format::percent),
            knob (id::spaceDucking, "Ducking", Format::percent) }, dsp::MeteredStage::space },

        // The rack shows the delay after the space. In the sound it comes before the space, so that the reverberation takes
        // its echoes.
        { "DELAY", id::delayOn, {
            combo (id::delayType, "Type", 2), toggle (id::delaySync, "Sync", 1), combo (id::delayDivision, "Division", 2),
            knob (id::delayTime, "Time", Format::milliseconds),
            knob (id::delayFeedback, "Feedback", Format::percent),
            knob (id::delayTone, "Tone", Format::percent),
            knob (id::delayWobble, "Wobble", Format::percent),
            knob (id::delayDrive, "Drive", Format::percent),
            knob (id::delayMix, "Mix", Format::percent) }, dsp::MeteredStage::delay },

        // The tape compressor, after the tape filter in the sound and before the master section. It is the last unit, below DELAY.
        { "COMPRESSOR", id::compOn, {
            combo (id::compDetector, "Detector", 2),
            knob (id::compThreshold, "Threshold", Format::decibel),
            knob (id::compRatio, "Ratio", Format::ratio),
            knob (id::compAttack, "Attack", Format::millisecondsFine),
            knob (id::compRelease, "Release", Format::milliseconds),
            knob (id::compKnee, "Knee", Format::decibel),
            knob (id::compMakeup, "Makeup", Format::decibel),
            knob (id::compDrive, "Drive", Format::percent),
            knob (id::compMix, "Mix", Format::percent) }, dsp::MeteredStage::compressor, true },
    };

    return panels;
}

const std::vector<PanelSpec>& tapePanels()
{
    static const std::vector<PanelSpec> panels {
        { "WOW & FLUTTER", id::wowFlutterOn, {
            toggle (id::wowFlutterSync, "Sync", 1), combo (id::wowFlutterLength, "Length", 2),
            knob (id::wowFlutterWow, "Wow", Format::percent),
            knob (id::wowFlutterFlutter, "Flutter", Format::percent),
            knob (id::wowFlutterRate, "Rate", Format::hertzOneDecimal),
            knob (id::wowFlutterRandom, "Random", Format::percent),
            knob (id::wowFlutterTempo, "Tempo", Format::bpm) } },

        { "WEAR", id::wearOn, {
            knob (id::wearAmount, "Amount", Format::percent),
            knob (id::wearFreqLoss, "Freq Loss", Format::percent),
            knob (id::wearDropouts, "Dropouts", Format::percent),
            knob (id::wearLevelVar, "Level Var", Format::percent),
            knob (id::wearTapeAge, "Tape Age", Format::percent) } },

        { "MECHANICS", id::mechanicsOn, {
            knob (id::mechanicsAmount, "Amount", Format::percent),
            knob (id::mechanicsMotor, "Motor", Format::percent),
            knob (id::mechanicsIntensity, "Intensity", Format::percent),
            knob (id::mechanicsRandom, "Random", Format::percent) } },

        { "TAPE STOP", id::tapeStopOn, {
            combo (id::tapeStopLength, "Length", 1) } },

        { "TAPE FILTER", id::tapeFilterOn, {
            knob (id::tapeFilterLowPass, "Low Pass", Format::hertz),
            knob (id::tapeFilterHighPass, "High Pass", Format::hertz),
            knob (id::tapeFilterResonance, "Resonance", Format::percent),
            knob (id::tapeFilterTilt, "Tilt", Format::tilt) } },

        { "MAGNETIC LOSS", id::magneticLossOn, {
            knob (id::magneticLossWear, "Wear", Format::percent),
            knob (id::magneticLossDropout, "Dropout", Format::percent),
            knob (id::magneticLossLoss, "Loss", Format::percent),
            knob (id::magneticLossDegrade, "Degrade", Format::percent),
            knob (id::magneticLossRandom, "Random", Format::percent),
            knob (id::magneticLossVolume, "Volume", Format::percent),
            knob (id::magneticLossHfLoss, "HF Loss", Format::percent),
            knob (id::magneticLossIntensity, "Intensity", Format::percent) } },

        { "STEREO", id::stereoOn, {
            knob (id::stereoWidth, "Width", Format::percent),
            knob (id::stereoCorrelation, "Correl.", Format::percent) } },

        // The master section has no ON switch: Output Protection is its only toggle.
        { "MASTER", nullptr, {
            toggle (id::masterProtection, "Protection", 1),
            knob (id::masterDrive, "Drive", Format::percent),
            knob (id::masterTone, "Tone", Format::percent),
            knob (id::masterLowCut, "Low Cut", Format::hertz),
            knob (id::masterHighCut, "High Cut", Format::hertz) } },
    };

    return panels;
}

// The vinyl section: the surface on the left, the record and the playback on the right.
const std::vector<PanelSpec>& vinylPanels()
{
    static const std::vector<PanelSpec> panels {
        { "SURFACE", nullptr, {
            knob (id::vinylMechNoise, "Mech Noise", Format::unitPercent),
            knob (id::vinylElecNoise, "Elec Noise", Format::unitPercent),
            knob (id::vinylWear, "Wear", Format::unitPercent),
            knob (id::vinylDust, "Dust", Format::unitPercent),
            knob (id::vinylScratch, "Scratch", Format::unitPercent),
            knob (id::vinylWarp, "Warp", Format::unitPercent) } },

        { "RECORD", nullptr, {
            combo (id::vinylRPM, "RPM", 2), trigger (id::vinylSpinDown, "Spin Down", 1),
            combo (id::vinylSpinLength, "Spin Length", 2),
            knob (id::vinylYear, "Year", Format::year),
            knob (id::vinylStereo, "Stereo", Format::unitPercent),
            knob (id::vinylInGain, "Input", Format::decibel),
            knob (id::vinylOutGain, "Output", Format::decibel) } },
    };

    return panels;
}

} // namespace

const std::vector<PanelSpec>& panelsOf (Page page)
{
    switch (page)
    {
        case Page::modules: return modulesPanels();
        case Page::tape:    return tapePanels();
        case Page::vinyl:   return vinylPanels();
    }

    return modulesPanels();
}

const std::vector<ControlSpec>& globalControls()
{
    static const std::vector<ControlSpec> controls {
        knob (id::magnitude, "Magnitude", Format::percent),
        knob (id::dryWet, "Dry/Wet", Format::percent),
        knob (id::inputGain, "Input", Format::decibel),
        knob (id::outputGain, "Output", Format::decibel),
        knob (id::globalStereoWidth, "Stereo Width", Format::percent),
        knob (id::analogDrift, "Analog Drift", Format::percent),
        knob (id::envFollowAmount, "Env Follow", Format::unitPercent),
    };

    return controls;
}

const ControlSpec& bypassControl()
{
    static const ControlSpec control = toggle (id::bypass, "BYPASS", 1);
    return control;
}

} // namespace hordak::ui
