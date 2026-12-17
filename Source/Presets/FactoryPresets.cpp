#include "FactoryPresets.h"

#include <algorithm>
#include <iterator>

#include "Parameters/ParameterIDs.h"

namespace hordak::presets
{

// The presets. Each one names the parameters it sets, and every other sound parameter is at its default when it loads.
// The values are starting points, chosen by the author and not yet listened to on a DAW: the owner tunes them.
//
// Choice indices used here: satType 0 is Tape and 1 is Tube Saturation; noiseType 4 is Analog Tape Hiss; spaceType 0 is
// Small Room and 1 is Vintage Plate; noiseType 2 is Cassette Hiss and 7 is Static Noise; satType 4 is Soft Clipping;
// delayType 0 is 60s, 1 is 70s and 2 is Dub; delayDivision 2 is 1/8 dotted and 3 is 1/4.
const std::vector<Preset>& factoryPresets()
{
    namespace id = hordak::params::id;

    static const std::vector<Preset> catalogue
    {
        { "Clean / Default", "Master", {} },

        { "Master", "Master", {
            { id::preampOn, 1.0f }, { id::preampDrive, 3.0f }, { id::preampSaturation, 25.0f },
            { id::satOn, 1.0f }, { id::satType, 0.0f }, { id::satDrive, 2.0f }, { id::satAmount, 20.0f }, { id::satHarmonics, 25.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 15.0f }, { id::magneticLossHfLoss, 15.0f }, { id::magneticLossDegrade, 10.0f },
            { id::masterLowCut, 25.0f } } },

        { "Guitarra", "Instruments", {
            { id::preampOn, 1.0f }, { id::preampDrive, 6.0f }, { id::preampSaturation, 45.0f },
            { id::satOn, 1.0f }, { id::satType, 1.0f }, { id::satDrive, 6.0f }, { id::satAmount, 40.0f }, { id::satHarmonics, 50.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 20.0f }, { id::magneticLossHfLoss, 25.0f }, { id::magneticLossDegrade, 15.0f },
            { id::wowFlutterOn, 1.0f }, { id::wowFlutterWow, 15.0f }, { id::wowFlutterFlutter, 10.0f }, { id::wowFlutterRandom, 50.0f },
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 10000.0f }, { id::tapeFilterHighPass, 80.0f },
            { id::spaceOn, 1.0f }, { id::spaceType, 0.0f }, { id::spaceSize, 40.0f }, { id::spaceDecay, 30.0f }, { id::spaceWet, 12.0f } } },

        { "Viol\xc3\xa3o", "Instruments", {
            { id::preampOn, 1.0f }, { id::preampDrive, 3.0f }, { id::preampSaturation, 20.0f },
            { id::satOn, 1.0f }, { id::satType, 0.0f }, { id::satDrive, 2.0f }, { id::satAmount, 15.0f }, { id::satHarmonics, 20.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 10.0f }, { id::magneticLossHfLoss, 10.0f }, { id::magneticLossDegrade, 5.0f },
            { id::wowFlutterOn, 1.0f }, { id::wowFlutterWow, 10.0f }, { id::wowFlutterFlutter, 8.0f }, { id::wowFlutterRandom, 40.0f },
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 14000.0f }, { id::tapeFilterHighPass, 70.0f },
            { id::noiseOn, 1.0f }, { id::noiseType, 4.0f }, { id::noiseAmount, 10.0f },
            { id::spaceOn, 1.0f }, { id::spaceType, 0.0f }, { id::spaceSize, 40.0f }, { id::spaceDecay, 35.0f }, { id::spaceWet, 15.0f },
            { id::masterLowCut, 30.0f } } },

        { "Baixo", "Instruments", {
            { id::preampOn, 1.0f }, { id::preampDrive, 4.0f }, { id::preampSaturation, 30.0f },
            { id::satOn, 1.0f }, { id::satType, 0.0f }, { id::satDrive, 4.0f }, { id::satAmount, 30.0f }, { id::satHarmonics, 40.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 15.0f }, { id::magneticLossHfLoss, 30.0f }, { id::magneticLossDegrade, 10.0f },
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 7000.0f }, { id::tapeFilterHighPass, 30.0f },
            { id::masterLowCut, 30.0f } } },

        { "Vocal", "Instruments", {
            { id::preampOn, 1.0f }, { id::preampDrive, 4.0f }, { id::preampSaturation, 20.0f },
            { id::satOn, 1.0f }, { id::satType, 0.0f }, { id::satDrive, 3.0f }, { id::satAmount, 20.0f }, { id::satHarmonics, 30.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 15.0f }, { id::magneticLossHfLoss, 15.0f }, { id::magneticLossDegrade, 10.0f },
            { id::wowFlutterOn, 1.0f }, { id::wowFlutterWow, 15.0f }, { id::wowFlutterFlutter, 8.0f }, { id::wowFlutterRandom, 40.0f },
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 12000.0f }, { id::tapeFilterHighPass, 100.0f },
            { id::spaceOn, 1.0f }, { id::spaceType, 1.0f }, { id::spaceWet, 18.0f }, { id::spaceDecay, 45.0f }, { id::spacePreDelay, 20.0f },
            { id::masterLowCut, 60.0f } } },

        { "50s analog tape", "Analog tape", {
            { id::preampOn, 1.0f }, { id::preampDrive, 6.0f }, { id::preampSaturation, 45.0f }, { id::preampNoise, 15.0f },
            { id::satOn, 1.0f }, { id::satType, 0.0f }, { id::satDrive, 6.0f }, { id::satAmount, 45.0f }, { id::satHarmonics, 50.0f }, { id::satTone, 45.0f },
            { id::noiseOn, 1.0f }, { id::noiseType, 4.0f }, { id::noiseAmount, 25.0f },
            { id::mechanicsOn, 1.0f }, { id::mechanicsAmount, 25.0f },
            { id::wowFlutterOn, 1.0f }, { id::wowFlutterWow, 45.0f }, { id::wowFlutterFlutter, 35.0f }, { id::wowFlutterRandom, 60.0f },
            { id::wearOn, 1.0f }, { id::wearAmount, 40.0f }, { id::wearFreqLoss, 60.0f }, { id::wearDropouts, 25.0f }, { id::wearLevelVar, 35.0f }, { id::wearTapeAge, 60.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossWear, 40.0f }, { id::magneticLossDropout, 25.0f }, { id::magneticLossLoss, 45.0f },
            { id::magneticLossHfLoss, 45.0f }, { id::magneticLossDegrade, 35.0f },
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 7000.0f }, { id::tapeFilterHighPass, 50.0f }, { id::tapeFilterResonance, 10.0f },
            { id::analogDrift, 20.0f } } },

        { "60s analog tape", "Analog tape", {
            { id::preampOn, 1.0f }, { id::preampDrive, 5.0f }, { id::preampSaturation, 35.0f }, { id::preampNoise, 10.0f },
            { id::satOn, 1.0f }, { id::satType, 0.0f }, { id::satDrive, 5.0f }, { id::satAmount, 35.0f }, { id::satHarmonics, 40.0f },
            { id::noiseOn, 1.0f }, { id::noiseType, 4.0f }, { id::noiseAmount, 15.0f },
            { id::mechanicsOn, 1.0f }, { id::mechanicsAmount, 15.0f },
            { id::wowFlutterOn, 1.0f }, { id::wowFlutterWow, 30.0f }, { id::wowFlutterFlutter, 20.0f }, { id::wowFlutterRandom, 50.0f },
            { id::wearOn, 1.0f }, { id::wearAmount, 25.0f }, { id::wearFreqLoss, 45.0f }, { id::wearDropouts, 15.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 30.0f }, { id::magneticLossHfLoss, 30.0f }, { id::magneticLossDegrade, 20.0f },
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 10000.0f }, { id::tapeFilterHighPass, 40.0f },
            { id::analogDrift, 10.0f } } },

        { "70s analog tape", "Analog tape", {
            { id::preampOn, 1.0f }, { id::preampDrive, 4.0f }, { id::preampSaturation, 25.0f }, { id::preampNoise, 5.0f },
            { id::satOn, 1.0f }, { id::satType, 0.0f }, { id::satDrive, 4.0f }, { id::satAmount, 20.0f }, { id::satHarmonics, 30.0f },
            { id::noiseOn, 1.0f }, { id::noiseType, 4.0f }, { id::noiseAmount, 8.0f },
            { id::wowFlutterOn, 1.0f }, { id::wowFlutterWow, 15.0f }, { id::wowFlutterFlutter, 10.0f }, { id::wowFlutterRandom, 40.0f },
            { id::wearOn, 1.0f }, { id::wearAmount, 10.0f }, { id::wearFreqLoss, 25.0f }, { id::wearDropouts, 5.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 15.0f }, { id::magneticLossHfLoss, 15.0f }, { id::magneticLossDegrade, 10.0f },
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 14000.0f }, { id::tapeFilterHighPass, 30.0f },
            { id::analogDrift, 5.0f } } },

        { "Cola de fita", "Analog tape", {
            { id::compOn, 1.0f }, { id::compThreshold, -20.0f }, { id::compRatio, 3.0f }, { id::compAttack, 15.0f },
            { id::compRelease, 150.0f }, { id::compKnee, 8.0f }, { id::compMakeup, 3.0f }, { id::compDrive, 25.0f }, { id::compMix, 100.0f } } },

        { "Voz de telefone", "Lo-fi", {
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 3400.0f }, { id::tapeFilterHighPass, 300.0f },
            { id::satOn, 1.0f }, { id::satType, 1.0f }, { id::satDrive, 5.0f }, { id::satAmount, 35.0f }, { id::satHarmonics, 40.0f },
            { id::digitalOn, 1.0f }, { id::digitalBits, 8.0f }, { id::digitalRate, 8.0f }, { id::digitalAmount, 60.0f },
            { id::codecOn, 1.0f }, { id::codecAmount, 90.0f }, { id::codecBandwidth, 30.0f },
            { id::noiseOn, 1.0f }, { id::noiseType, 2.0f }, { id::noiseAmount, 10.0f } } },

        { "R\xc3\xa1" "dio AM", "Lo-fi", {
            { id::tapeFilterOn, 1.0f }, { id::tapeFilterLowPass, 4500.0f }, { id::tapeFilterHighPass, 500.0f },
            { id::satOn, 1.0f }, { id::satType, 4.0f }, { id::satDrive, 6.0f }, { id::satAmount, 40.0f },
            { id::codecOn, 1.0f }, { id::codecAmount, 50.0f }, { id::codecBandwidth, 40.0f },
            { id::noiseOn, 1.0f }, { id::noiseType, 7.0f }, { id::noiseAmount, 25.0f } } },

        { "Fita gasta", "Lo-fi", {
            { id::wearOn, 1.0f }, { id::wearAmount, 60.0f }, { id::wearFreqLoss, 50.0f }, { id::wearDropouts, 40.0f }, { id::wearTapeAge, 60.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 40.0f }, { id::magneticLossDegrade, 40.0f }, { id::magneticLossDropout, 20.0f },
            { id::wowFlutterOn, 1.0f }, { id::wowFlutterWow, 40.0f }, { id::wowFlutterFlutter, 30.0f }, { id::wowFlutterRandom, 60.0f },
            { id::noiseOn, 1.0f }, { id::noiseType, 2.0f }, { id::noiseAmount, 25.0f } } },

        { "Gravador 8 pistas", "Lo-fi", {
            { id::preampOn, 1.0f }, { id::preampDrive, 3.0f }, { id::preampSaturation, 30.0f },
            { id::satOn, 1.0f }, { id::satType, 0.0f }, { id::satDrive, 4.0f }, { id::satAmount, 30.0f }, { id::satHarmonics, 35.0f },
            { id::magneticLossOn, 1.0f }, { id::magneticLossLoss, 20.0f }, { id::magneticLossHfLoss, 25.0f }, { id::magneticLossDegrade, 10.0f },
            { id::noiseOn, 1.0f }, { id::noiseType, 2.0f }, { id::noiseAmount, 8.0f },
            { id::spaceOn, 1.0f }, { id::spaceType, 0.0f }, { id::spaceWet, 10.0f }, { id::spaceDecay, 25.0f } } },

        { "Vinil antigo", "Lo-fi", {
            { id::vinylYear, 1958.0f }, { id::vinylMechNoise, 0.3f }, { id::vinylElecNoise, 0.2f }, { id::vinylWear, 0.5f },
            { id::vinylDust, 0.45f }, { id::vinylWarp, 0.2f } } },

        { "Eco 60s", "Delay", {
            { id::delayOn, 1.0f }, { id::delayType, 0.0f }, { id::delayTime, 260.0f }, { id::delaySync, 0.0f },
            { id::delayFeedback, 35.0f }, { id::delayTone, 70.0f }, { id::delayWobble, 20.0f }, { id::delayDrive, 15.0f }, { id::delayMix, 30.0f } } },

        { "Eco 70s", "Delay", {
            { id::delayOn, 1.0f }, { id::delayType, 1.0f }, { id::delayTime, 330.0f }, { id::delaySync, 0.0f },
            { id::delayFeedback, 50.0f }, { id::delayTone, 45.0f }, { id::delayWobble, 45.0f }, { id::delayDrive, 50.0f }, { id::delayMix, 40.0f } } },

        { "Dub", "Delay", {
            { id::delayOn, 1.0f }, { id::delayType, 2.0f }, { id::delayTime, 375.0f }, { id::delaySync, 1.0f }, { id::delayDivision, 2.0f },
            { id::delayFeedback, 70.0f }, { id::delayTone, 45.0f }, { id::delayWobble, 25.0f }, { id::delayDrive, 40.0f }, { id::delayMix, 45.0f } } },
    };

    return catalogue;
}

void applyPreset (juce::AudioProcessorValueTreeState& apvts, const Preset& preset)
{
    // The performance controls are not part of a sound, so a preset leaves them as they are.
    const juce::AudioProcessorParameter* const performanceControls[]
    {
        apvts.getParameter (hordak::params::id::bypass),
        apvts.getParameter (hordak::params::id::magnitude),
        apvts.getParameter (hordak::params::id::dryWet)
    };

    // Everything else goes back to its default first, so a parameter that the preset does not name cannot keep an old value.
    for (auto* parameter : apvts.processor.getParameters())
    {
        const auto kept = std::find (std::begin (performanceControls), std::end (performanceControls), parameter)
                          != std::end (performanceControls);

        if (! kept)
            parameter->setValueNotifyingHost (parameter->getDefaultValue());
    }

    for (const auto& value : preset.values)
    {
        if (auto* parameter = apvts.getParameter (value.parameterId))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value.value));
        else
            jassertfalse;   // a preset names a parameter that the layout does not have; the tests check this
    }
}

} // namespace hordak::presets
