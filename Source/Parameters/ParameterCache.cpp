#include "ParameterCache.h"
#include "ParameterIDs.h"

#include "../DSP/NoiseEngine.h"
#include "../DSP/Saturation.h"
#include "../DSP/DigitalDegradation.h"
#include "../DSP/Codec.h"
#include "../DSP/TapeStop.h"
#include "../DSP/MagneticLoss.h"
#include "../DSP/TapeFilter.h"
#include "../DSP/SpaceReverb.h"
#include "../DSP/TapeDelay.h"
#include "../DSP/TapeCompressor.h"

namespace hordak::params
{

namespace
{
    std::atomic<float>* findRaw (juce::AudioProcessorValueTreeState& apvts, const char* identifier)
    {
        auto* raw = apvts.getRawParameterValue (identifier);
        jassert (raw != nullptr);
        return raw;
    }

    // A choice stores its index as a float. Rounding and clamping keep a stray value
    // from indexing outside its list.
    int readChoice (const std::atomic<float>* raw, int numChoices) noexcept
    {
        return juce::jlimit (0, numChoices - 1, juce::roundToInt (raw->load (std::memory_order_relaxed)));
    }

    // A value that is already a fraction (0 to 1), clamped in case the host sends a stray value.
    float readUnit (const std::atomic<float>* raw) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, raw->load (std::memory_order_relaxed));
    }
    // A percentage (0 to 100) as a fraction (0 to 1).
    float readPercent (const std::atomic<float>* raw) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, 0.01f * raw->load (std::memory_order_relaxed));
    }

    // A bipolar percentage (-100 to 100) as a fraction (-1 to 1).
    float readBipolar (const std::atomic<float>* raw) noexcept
    {
        return juce::jlimit (-1.0f, 1.0f, 0.01f * raw->load (std::memory_order_relaxed));
    }

    // A stereo width from 0 % to 200 % as a factor (0 to 2).
    float readWidth (const std::atomic<float>* raw) noexcept
    {
        return juce::jlimit (0.0f, 2.0f, 0.01f * raw->load (std::memory_order_relaxed));
    }

    bool readToggle (const std::atomic<float>* raw) noexcept
    {
        return raw->load (std::memory_order_relaxed) > 0.5f;
    }
}

void ParameterCache::bind (juce::AudioProcessorValueTreeState& apvts)
{
    inputGain = findRaw (apvts, id::inputGain);
    outputGain = findRaw (apvts, id::outputGain);

    noiseOn = findRaw (apvts, id::noiseOn);
    noiseType = findRaw (apvts, id::noiseType);
    noiseRouting = findRaw (apvts, id::noiseRouting);
    noiseAmount = findRaw (apvts, id::noiseAmount);
    noiseTone = findRaw (apvts, id::noiseTone);
    noiseHighCut = findRaw (apvts, id::noiseHighCut);
    noiseLowCut = findRaw (apvts, id::noiseLowCut);
    noiseStereo = findRaw (apvts, id::noiseStereo);
    noiseFollow = findRaw (apvts, id::noiseFollow);
    noiseDucking = findRaw (apvts, id::noiseDucking);
    noiseTexture = findRaw (apvts, id::noiseTexture);
    noiseRandom = findRaw (apvts, id::noiseRandom);

    satOn = findRaw (apvts, id::satOn);
    satType = findRaw (apvts, id::satType);
    satBoost = findRaw (apvts, id::satBoost);
    satDrive = findRaw (apvts, id::satDrive);
    satAmount = findRaw (apvts, id::satAmount);
    satTone = findRaw (apvts, id::satTone);
    satBias = findRaw (apvts, id::satBias);
    satHarmonics = findRaw (apvts, id::satHarmonics);
    satMix = findRaw (apvts, id::satMix);
    satOutput = findRaw (apvts, id::satOutput);

    digitalOn = findRaw (apvts, id::digitalOn);
    digitalInterp = findRaw (apvts, id::digitalInterp);
    digitalAmount = findRaw (apvts, id::digitalAmount);
    digitalBits = findRaw (apvts, id::digitalBits);
    digitalRate = findRaw (apvts, id::digitalRate);
    digitalCrush = findRaw (apvts, id::digitalCrush);
    digitalJitter = findRaw (apvts, id::digitalJitter);
    digitalNoise = findRaw (apvts, id::digitalNoise);
    digitalTone = findRaw (apvts, id::digitalTone);
    digitalArtifacts = findRaw (apvts, id::digitalArtifacts);
    digitalMix = findRaw (apvts, id::digitalMix);

    codecOn = findRaw (apvts, id::codecOn);
    codecAmount = findRaw (apvts, id::codecAmount);
    codecBandwidth = findRaw (apvts, id::codecBandwidth);
    codecSmear = findRaw (apvts, id::codecSmear);
    codecMix = findRaw (apvts, id::codecMix);

    preampOn = findRaw (apvts, id::preampOn);
    preampInputBoost = findRaw (apvts, id::preampInputBoost);
    preampDrive = findRaw (apvts, id::preampDrive);
    preampTone = findRaw (apvts, id::preampTone);
    preampSaturation = findRaw (apvts, id::preampSaturation);
    preampNoise = findRaw (apvts, id::preampNoise);
    preampOutput = findRaw (apvts, id::preampOutput);

    wearOn = findRaw (apvts, id::wearOn);
    wearAmount = findRaw (apvts, id::wearAmount);
    wearFreqLoss = findRaw (apvts, id::wearFreqLoss);
    wearDropouts = findRaw (apvts, id::wearDropouts);
    wearLevelVar = findRaw (apvts, id::wearLevelVar);
    wearTapeAge = findRaw (apvts, id::wearTapeAge);

    mechanicsOn = findRaw (apvts, id::mechanicsOn);
    mechanicsAmount = findRaw (apvts, id::mechanicsAmount);
    mechanicsMotor = findRaw (apvts, id::mechanicsMotor);
    mechanicsIntensity = findRaw (apvts, id::mechanicsIntensity);
    mechanicsRandom = findRaw (apvts, id::mechanicsRandom);

    wowFlutterOn = findRaw (apvts, id::wowFlutterOn);
    wowFlutterSync = findRaw (apvts, id::wowFlutterSync);
    wowFlutterLength = findRaw (apvts, id::wowFlutterLength);
    wowFlutterWow = findRaw (apvts, id::wowFlutterWow);
    wowFlutterFlutter = findRaw (apvts, id::wowFlutterFlutter);
    wowFlutterRate = findRaw (apvts, id::wowFlutterRate);
    wowFlutterRandom = findRaw (apvts, id::wowFlutterRandom);
    wowFlutterTempo = findRaw (apvts, id::wowFlutterTempo);

    stereoOn = findRaw (apvts, id::stereoOn);
    stereoWidth = findRaw (apvts, id::stereoWidth);
    stereoCorrelation = findRaw (apvts, id::stereoCorrelation);
    globalStereoWidth = findRaw (apvts, id::globalStereoWidth);
    analogDrift = findRaw (apvts, id::analogDrift);

    tapeStopOn = findRaw (apvts, id::tapeStopOn);
    tapeStopLength = findRaw (apvts, id::tapeStopLength);

    magneticLossOn = findRaw (apvts, id::magneticLossOn);
    magneticLossWear = findRaw (apvts, id::magneticLossWear);
    magneticLossDropout = findRaw (apvts, id::magneticLossDropout);
    magneticLossLoss = findRaw (apvts, id::magneticLossLoss);
    magneticLossDegrade = findRaw (apvts, id::magneticLossDegrade);
    magneticLossRandom = findRaw (apvts, id::magneticLossRandom);
    magneticLossVolume = findRaw (apvts, id::magneticLossVolume);
    magneticLossHfLoss = findRaw (apvts, id::magneticLossHfLoss);
    magneticLossIntensity = findRaw (apvts, id::magneticLossIntensity);

    tapeFilterOn = findRaw (apvts, id::tapeFilterOn);
    tapeFilterLowPass = findRaw (apvts, id::tapeFilterLowPass);
    tapeFilterHighPass = findRaw (apvts, id::tapeFilterHighPass);
    tapeFilterResonance = findRaw (apvts, id::tapeFilterResonance);
    tapeFilterTilt = findRaw (apvts, id::tapeFilterTilt);

    spaceOn = findRaw (apvts, id::spaceOn);
    spaceType = findRaw (apvts, id::spaceType);
    spaceSize = findRaw (apvts, id::spaceSize);
    spaceDecay = findRaw (apvts, id::spaceDecay);
    spacePreDelay = findRaw (apvts, id::spacePreDelay);
    spaceDamping = findRaw (apvts, id::spaceDamping);
    spaceDiffusion = findRaw (apvts, id::spaceDiffusion);
    spaceTone = findRaw (apvts, id::spaceTone);
    spaceWidth = findRaw (apvts, id::spaceWidth);
    spaceWet = findRaw (apvts, id::spaceWet);
    spaceDry = findRaw (apvts, id::spaceDry);
    spaceDucking = findRaw (apvts, id::spaceDucking);
    delayOn = findRaw (apvts, id::delayOn);
    delayType = findRaw (apvts, id::delayType);
    delayTime = findRaw (apvts, id::delayTime);
    delaySync = findRaw (apvts, id::delaySync);
    delayDivision = findRaw (apvts, id::delayDivision);
    delayFeedback = findRaw (apvts, id::delayFeedback);
    delayTone = findRaw (apvts, id::delayTone);
    delayWobble = findRaw (apvts, id::delayWobble);
    delayDrive = findRaw (apvts, id::delayDrive);
    delayMix = findRaw (apvts, id::delayMix);

    compOn = findRaw (apvts, id::compOn);
    compDetector = findRaw (apvts, id::compDetector);
    compThreshold = findRaw (apvts, id::compThreshold);
    compRatio = findRaw (apvts, id::compRatio);
    compAttack = findRaw (apvts, id::compAttack);
    compRelease = findRaw (apvts, id::compRelease);
    compKnee = findRaw (apvts, id::compKnee);
    compMakeup = findRaw (apvts, id::compMakeup);
    compDrive = findRaw (apvts, id::compDrive);
    compMix = findRaw (apvts, id::compMix);

    masterProtection = findRaw (apvts, id::masterProtection);
    masterDrive = findRaw (apvts, id::masterDrive);
    masterTone = findRaw (apvts, id::masterTone);
    masterLowCut = findRaw (apvts, id::masterLowCut);
    masterHighCut = findRaw (apvts, id::masterHighCut);

    magnitude = findRaw (apvts, id::magnitude);
    dryWet = findRaw (apvts, id::dryWet);
    bypass = findRaw (apvts, id::bypass);

    vinylMechNoise = findRaw (apvts, id::vinylMechNoise);
    vinylElecNoise = findRaw (apvts, id::vinylElecNoise);
    vinylWear = findRaw (apvts, id::vinylWear);
    vinylDust = findRaw (apvts, id::vinylDust);
    vinylScratch = findRaw (apvts, id::vinylScratch);
    vinylWarp = findRaw (apvts, id::vinylWarp);
    vinylYear = findRaw (apvts, id::vinylYear);
    vinylRPM = findRaw (apvts, id::vinylRPM);
    vinylSpinDown = findRaw (apvts, id::vinylSpinDown);
    vinylSpinLength = findRaw (apvts, id::vinylSpinLength);
    vinylStereo = findRaw (apvts, id::vinylStereo);
    vinylInGain = findRaw (apvts, id::vinylInGain);
    vinylOutGain = findRaw (apvts, id::vinylOutGain);
    envFollowAmount = findRaw (apvts, id::envFollowAmount);

    bound = true;
}

void ParameterCache::read (dsp::SignalSettings& settings) const noexcept
{
    if (! bound)
        return;

    settings.inputGainDb = inputGain->load (std::memory_order_relaxed);
    settings.outputGainDb = outputGain->load (std::memory_order_relaxed);

    auto& noise = settings.noise;
    noise.enabled = readToggle (noiseOn);
    noise.type = static_cast<dsp::NoiseType> (readChoice (noiseType, static_cast<int> (dsp::NoiseType::count)));
    noise.afterOutputGain = readChoice (noiseRouting, 2) == 1;   // 0 = Pre, 1 = Post
    noise.amount = readPercent (noiseAmount);
    noise.tone = readPercent (noiseTone);
    noise.highCutHz = noiseHighCut->load (std::memory_order_relaxed);
    noise.lowCutHz = noiseLowCut->load (std::memory_order_relaxed);
    noise.stereo = readPercent (noiseStereo);
    noise.follow = readPercent (noiseFollow);
    noise.ducking = readPercent (noiseDucking);
    noise.texture = readPercent (noiseTexture);
    noise.randomness = readPercent (noiseRandom);

    auto& sat = settings.saturation;
    sat.enabled = readToggle (satOn);
    sat.type = static_cast<dsp::SaturationType> (readChoice (satType, static_cast<int> (dsp::SaturationType::count)));
    sat.boost = readToggle (satBoost);
    sat.driveDb = satDrive->load (std::memory_order_relaxed);
    sat.amount = readPercent (satAmount);
    sat.tone = readPercent (satTone);
    sat.bias = readBipolar (satBias);
    sat.harmonics = readPercent (satHarmonics);
    sat.mix = readPercent (satMix);
    sat.outputDb = satOutput->load (std::memory_order_relaxed);

    auto& dig = settings.digital;
    dig.enabled = readToggle (digitalOn);
    dig.interpolation = static_cast<dsp::DigitalInterpolation> (readChoice (digitalInterp, static_cast<int> (dsp::DigitalInterpolation::count)));
    dig.amount = readPercent (digitalAmount);
    dig.bits = digitalBits->load (std::memory_order_relaxed);
    dig.rateHz = 1000.0f * digitalRate->load (std::memory_order_relaxed);   // the parameter is in kHz
    dig.crush = readPercent (digitalCrush);
    dig.jitter = readPercent (digitalJitter);
    dig.noise = readPercent (digitalNoise);
    dig.tone = readPercent (digitalTone);
    dig.artifacts = readPercent (digitalArtifacts);
    dig.mix = readPercent (digitalMix);

    auto& codec = settings.codec;
    codec.enabled = readToggle (codecOn);
    codec.amount = readPercent (codecAmount);
    codec.bandwidth = readPercent (codecBandwidth);
    codec.smear = readPercent (codecSmear);
    codec.mix = readPercent (codecMix);

    auto& pre = settings.preamp;
    pre.enabled = readToggle (preampOn);
    pre.boost = readToggle (preampInputBoost);
    pre.driveDb = preampDrive->load (std::memory_order_relaxed);
    pre.tone = readPercent (preampTone);
    pre.saturation = readPercent (preampSaturation);
    pre.noise = readPercent (preampNoise);
    pre.outputDb = preampOutput->load (std::memory_order_relaxed);

    auto& wear = settings.wear;
    wear.enabled = readToggle (wearOn);
    wear.amount = readPercent (wearAmount);
    wear.freqLoss = readPercent (wearFreqLoss);
    wear.dropouts = readPercent (wearDropouts);
    wear.levelVariation = readPercent (wearLevelVar);
    wear.tapeAge = readPercent (wearTapeAge);

    auto& mech = settings.mechanics;
    mech.enabled = readToggle (mechanicsOn);
    mech.amount = readPercent (mechanicsAmount);
    mech.motor = readPercent (mechanicsMotor);
    mech.intensity = readPercent (mechanicsIntensity);
    mech.randomness = readPercent (mechanicsRandom);

    auto& wow = settings.wowFlutter;
    wow.enabled = readToggle (wowFlutterOn);
    wow.sync = readToggle (wowFlutterSync);
    wow.lengthIndex = readChoice (wowFlutterLength, dsp::wowFlutterLengthCount);
    wow.wowDepth = readPercent (wowFlutterWow);
    wow.flutterDepth = readPercent (wowFlutterFlutter);
    wow.flutterRateHz = wowFlutterRate->load (std::memory_order_relaxed);
    wow.randomness = readPercent (wowFlutterRandom);
    wow.tempoBpm = wowFlutterTempo->load (std::memory_order_relaxed);

    auto& stereo = settings.stereo;
    stereo.enabled = readToggle (stereoOn);
    stereo.width = readWidth (stereoWidth);
    stereo.correlation = readPercent (stereoCorrelation);

    settings.globalStereoWidth = readWidth (globalStereoWidth);
    settings.analogDrift = readPercent (analogDrift);

    auto& tape = settings.tapeStop;
    tape.engaged = readToggle (tapeStopOn);
    tape.lengthIndex = readChoice (tapeStopLength, dsp::tapeStopLengthCount);

    auto& magnetic = settings.magneticLoss;
    magnetic.enabled = readToggle (magneticLossOn);
    magnetic.wear = readPercent (magneticLossWear);
    magnetic.dropout = readPercent (magneticLossDropout);
    magnetic.loss = readPercent (magneticLossLoss);
    magnetic.degrade = readPercent (magneticLossDegrade);
    magnetic.randomness = readPercent (magneticLossRandom);
    magnetic.volume = readPercent (magneticLossVolume);
    magnetic.hfLoss = readPercent (magneticLossHfLoss);
    magnetic.intensity = readPercent (magneticLossIntensity);

    auto& filter = settings.tapeFilter;
    filter.enabled = readToggle (tapeFilterOn);
    filter.lowPassHz = tapeFilterLowPass->load (std::memory_order_relaxed);
    filter.highPassHz = tapeFilterHighPass->load (std::memory_order_relaxed);
    filter.resonance = readPercent (tapeFilterResonance);
    filter.tilt = readBipolar (tapeFilterTilt);

    auto& space = settings.space;
    space.enabled = readToggle (spaceOn);
    space.type = static_cast<dsp::SpaceType> (readChoice (spaceType, static_cast<int> (dsp::SpaceType::count)));
    space.size = readPercent (spaceSize);
    space.decay = readPercent (spaceDecay);
    space.preDelayMs = spacePreDelay->load (std::memory_order_relaxed);
    space.damping = readPercent (spaceDamping);
    space.diffusion = readPercent (spaceDiffusion);
    space.tone = readPercent (spaceTone);
    space.width = readWidth (spaceWidth);
    space.wet = readPercent (spaceWet);
    space.dry = readPercent (spaceDry);
    space.ducking = readPercent (spaceDucking);

    settings.delay.enabled = readToggle (delayOn);
    settings.delay.type = static_cast<dsp::TapeDelayType> (readChoice (delayType, static_cast<int> (dsp::TapeDelayType::count)));
    settings.delay.timeMs = delayTime->load (std::memory_order_relaxed);
    settings.delay.sync = readToggle (delaySync);
    settings.delay.divisionIndex = readChoice (delayDivision, dsp::tapeDelayDivisionCount);
    settings.delay.feedback = readPercent (delayFeedback);
    settings.delay.tone = readPercent (delayTone);
    settings.delay.wobble = readPercent (delayWobble);
    settings.delay.drive = readPercent (delayDrive);
    settings.delay.mix = readPercent (delayMix);

    auto& comp = settings.compressor;
    comp.enabled = readToggle (compOn);
    comp.detector = static_cast<dsp::CompressorDetector> (readChoice (compDetector, static_cast<int> (dsp::CompressorDetector::count)));
    comp.thresholdDb = compThreshold->load (std::memory_order_relaxed);
    comp.ratio = compRatio->load (std::memory_order_relaxed);
    comp.attackMs = compAttack->load (std::memory_order_relaxed);
    comp.releaseMs = compRelease->load (std::memory_order_relaxed);
    comp.kneeDb = compKnee->load (std::memory_order_relaxed);
    comp.makeupDb = compMakeup->load (std::memory_order_relaxed);
    comp.drive = readPercent (compDrive);
    comp.mix = readPercent (compMix);

    settings.outputProtection = readToggle (masterProtection);
    settings.master.drive = readPercent (masterDrive);
    settings.master.tone = readPercent (masterTone);
    settings.master.lowCutHz = masterLowCut->load (std::memory_order_relaxed);
    settings.master.highCutHz = masterHighCut->load (std::memory_order_relaxed);

    settings.magnitude = readPercent (magnitude);
    settings.dryWet = readPercent (dryWet);
    settings.bypass = readToggle (bypass);

    settings.vinyl.mechanicalNoise = readUnit (vinylMechNoise);
    settings.vinyl.electricalNoise = readUnit (vinylElecNoise);
    settings.vinyl.wear = readUnit (vinylWear);
    settings.vinyl.dust = readUnit (vinylDust);
    settings.vinyl.scratch = readUnit (vinylScratch);
    settings.vinyl.warp = readUnit (vinylWarp);
    settings.vinyl.year = juce::jlimit (1920, 2020, juce::roundToInt (vinylYear->load (std::memory_order_relaxed)));
    settings.vinyl.rpm = hordak::dsp::vinylRpmChoices[static_cast<std::size_t> (readChoice (vinylRPM, 3))];
    settings.vinyl.spinDown = vinylSpinDown->load (std::memory_order_relaxed);
    settings.vinyl.spinLength = readChoice (vinylSpinLength, dsp::tapeStopLengthCount);
    settings.vinyl.stereo = readUnit (vinylStereo);
    settings.vinyl.inputGainDb = vinylInGain->load (std::memory_order_relaxed);
    settings.vinyl.outputGainDb = vinylOutGain->load (std::memory_order_relaxed);
    settings.envelopeFollowAmount = readUnit (envFollowAmount);
}

} // namespace hordak::params
