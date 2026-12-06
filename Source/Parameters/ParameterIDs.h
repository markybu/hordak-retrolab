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
}
