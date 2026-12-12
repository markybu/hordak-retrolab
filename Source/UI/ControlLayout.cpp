#include "ControlLayout.h"

#include "../Parameters/ParameterIDs.h"

#include <utility>

namespace hordak::ui
{

namespace
{
namespace id = hordak::params::id;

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

RowSpec spreadRow (std::vector<ControlSpec> controls)
{
    return { RowLayout::spread, false, std::move (controls) };
}

RowSpec knobRow (std::vector<ControlSpec> controls)
{
    return { RowLayout::pitch, false, std::move (controls) };
}

// Knobs centred in the rest of the panel, for panels with one row of knobs (Codec, Mechanics, Stereo and so on).
RowSpec fillRow (std::vector<ControlSpec> controls)
{
    return { RowLayout::pitch, true, std::move (controls) };
}

const std::vector<PanelSpec>& modulesPanels()
{
    static const std::vector<PanelSpec> panels {
        { "NOISE", id::noiseOn, {
            spreadRow ({ combo (id::noiseType, "Type", 2), combo (id::noiseRouting, "Routing", 1) }),
            knobRow ({ knob (id::noiseAmount, "Amount", Format::percent),
                       knob (id::noiseTone, "Tone", Format::percent),
                       knob (id::noiseHighCut, "High Cut", Format::hertz),
                       knob (id::noiseLowCut, "Low Cut", Format::hertz),
                       knob (id::noiseStereo, "Stereo", Format::percent) }),
            knobRow ({ knob (id::noiseFollow, "Follow", Format::percent),
                       knob (id::noiseDucking, "Ducking", Format::percent),
                       knob (id::noiseTexture, "Texture", Format::percent),
                       knob (id::noiseRandom, "Random", Format::percent) }) } },

        { "SATURATION", id::satOn, {
            spreadRow ({ combo (id::satType, "Type", 2), toggle (id::satBoost, "Boost", 1) }),
            knobRow ({ knob (id::satDrive, "Drive", Format::decibel),
                       knob (id::satAmount, "Amount", Format::percent),
                       knob (id::satTone, "Tone", Format::percent),
                       knob (id::satBias, "Bias", Format::percentBipolar),
                       knob (id::satHarmonics, "Harmonics", Format::percent) }),
            knobRow ({ knob (id::satMix, "Mix", Format::percent),
                       knob (id::satOutput, "Output", Format::decibel) }) } },

        { "DIGITAL", id::digitalOn, {
            spreadRow ({ combo (id::digitalInterp, "Interp", 1) }),
            knobRow ({ knob (id::digitalAmount, "Amount", Format::percent),
                       knob (id::digitalBits, "Bits", Format::bits),
                       knob (id::digitalRate, "Rate", Format::kiloHertzRate),
                       knob (id::digitalCrush, "Crush", Format::percent),
                       knob (id::digitalJitter, "Jitter", Format::percent) }),
            knobRow ({ knob (id::digitalNoise, "Noise", Format::percent),
                       knob (id::digitalTone, "Tone", Format::percent),
                       knob (id::digitalArtifacts, "Artifacts", Format::percent),
                       knob (id::digitalMix, "Mix", Format::percent) }) } },

        { "CODEC", id::codecOn, {
            fillRow ({ knob (id::codecAmount, "Amount", Format::percent),
                       knob (id::codecBandwidth, "Bandwidth", Format::percent),
                       knob (id::codecSmear, "Smear", Format::percent),
                       knob (id::codecMix, "Mix", Format::percent) }) } },

        { "PREAMP", id::preampOn, {
            spreadRow ({ toggle (id::preampInputBoost, "Input Boost", 1) }),
            fillRow ({ knob (id::preampDrive, "Drive", Format::decibel),
                       knob (id::preampTone, "Tone", Format::percent),
                       knob (id::preampSaturation, "Saturation", Format::percent),
                       knob (id::preampNoise, "Noise", Format::percent),
                       knob (id::preampOutput, "Output", Format::decibel) }) } },

        { "SPACE", id::spaceOn, {
            spreadRow ({ combo (id::spaceType, "Type", 1) }),
            knobRow ({ knob (id::spaceSize, "Size", Format::percent),
                       knob (id::spaceDecay, "Decay", Format::percent),
                       knob (id::spacePreDelay, "Pre-delay", Format::milliseconds),
                       knob (id::spaceDamping, "Damping", Format::percent),
                       knob (id::spaceDiffusion, "Diffusion", Format::percent) }),
            knobRow ({ knob (id::spaceTone, "Tone", Format::percent),
                       knob (id::spaceWidth, "Width", Format::percent),
                       knob (id::spaceWet, "Wet", Format::percent),
                       knob (id::spaceDry, "Dry", Format::percent),
                       knob (id::spaceDucking, "Ducking", Format::percent) }) } },
    };

    return panels;
}

const std::vector<PanelSpec>& tapePanels()
{
    static const std::vector<PanelSpec> panels {
        { "WOW & FLUTTER", id::wowFlutterOn, {
            spreadRow ({ toggle (id::wowFlutterSync, "Sync", 1), combo (id::wowFlutterLength, "Length", 2) }),
            knobRow ({ knob (id::wowFlutterWow, "Wow", Format::percent),
                       knob (id::wowFlutterFlutter, "Flutter", Format::percent),
                       knob (id::wowFlutterRate, "Rate", Format::hertzOneDecimal),
                       knob (id::wowFlutterRandom, "Random", Format::percent) }),
            knobRow ({ knob (id::wowFlutterTempo, "Tempo", Format::bpm) }) } },

        { "WEAR", id::wearOn, {
            knobRow ({ knob (id::wearAmount, "Amount", Format::percent),
                       knob (id::wearFreqLoss, "Freq Loss", Format::percent),
                       knob (id::wearDropouts, "Dropouts", Format::percent),
                       knob (id::wearLevelVar, "Level Var", Format::percent) }),
            knobRow ({ knob (id::wearTapeAge, "Tape Age", Format::percent) }) } },

        { "MECHANICS", id::mechanicsOn, {
            fillRow ({ knob (id::mechanicsAmount, "Amount", Format::percent),
                       knob (id::mechanicsMotor, "Motor", Format::percent),
                       knob (id::mechanicsIntensity, "Intensity", Format::percent),
                       knob (id::mechanicsRandom, "Random", Format::percent) }) } },

        { "TAPE STOP", id::tapeStopOn, {
            spreadRow ({ combo (id::tapeStopLength, "Length", 1) }) } },

        { "TAPE FILTER", id::tapeFilterOn, {
            fillRow ({ knob (id::tapeFilterLowPass, "Low Pass", Format::hertz),
                       knob (id::tapeFilterHighPass, "High Pass", Format::hertz),
                       knob (id::tapeFilterResonance, "Resonance", Format::percent),
                       knob (id::tapeFilterTilt, "Tilt", Format::tilt) }) } },

        { "MAGNETIC LOSS", id::magneticLossOn, {
            knobRow ({ knob (id::magneticLossWear, "Wear", Format::percent),
                       knob (id::magneticLossDropout, "Dropout", Format::percent),
                       knob (id::magneticLossLoss, "Loss", Format::percent),
                       knob (id::magneticLossDegrade, "Degrade", Format::percent) }),
            knobRow ({ knob (id::magneticLossRandom, "Random", Format::percent),
                       knob (id::magneticLossVolume, "Volume", Format::percent),
                       knob (id::magneticLossHfLoss, "HF Loss", Format::percent),
                       knob (id::magneticLossIntensity, "Intensity", Format::percent) }) } },

        { "STEREO", id::stereoOn, {
            fillRow ({ knob (id::stereoWidth, "Width", Format::percent),
                       knob (id::stereoCorrelation, "Correl.", Format::percent) }) } },

        // The master section has no ON switch: Output Protection is its only toggle.
        { "MASTER", nullptr, {
            spreadRow ({ toggle (id::masterProtection, "Protection", 1) }),
            fillRow ({ knob (id::masterDrive, "Drive", Format::percent),
                       knob (id::masterTone, "Tone", Format::percent),
                       knob (id::masterLowCut, "Low Cut", Format::hertz),
                       knob (id::masterHighCut, "High Cut", Format::hertz) }) } },
    };

    return panels;
}

// The vinyl section: the surface on the left, the record and the playback on the right.
const std::vector<PanelSpec>& vinylPanels()
{
    static const std::vector<PanelSpec> panels {
        { "SURFACE", nullptr, {
            fillRow ({ knob (id::vinylMechNoise, "Mech Noise", Format::unitPercent),
                       knob (id::vinylElecNoise, "Elec Noise", Format::unitPercent),
                       knob (id::vinylWear, "Wear", Format::unitPercent),
                       knob (id::vinylDust, "Dust", Format::unitPercent),
                       knob (id::vinylScratch, "Scratch", Format::unitPercent),
                       knob (id::vinylWarp, "Warp", Format::unitPercent) }) } },

        { "RECORD", nullptr, {
            spreadRow ({ combo (id::vinylRPM, "RPM", 2), trigger (id::vinylSpinDown, "Spin Down", 1) }),
            fillRow ({ knob (id::vinylYear, "Year", Format::year),
                       knob (id::vinylStereo, "Stereo", Format::unitPercent),
                       knob (id::vinylInGain, "Input", Format::decibel),
                       knob (id::vinylOutGain, "Output", Format::decibel) }) } },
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

int columnsOf (Page page)
{
    switch (page)
    {
        case Page::modules: return 3;
        case Page::tape:    return 4;
        case Page::vinyl:   return 2;
    }

    return 3;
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
