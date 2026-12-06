#pragma once

// Parameter identifiers. A saved preset or host automation refers to these strings,
// so changing one later breaks recall. Add new IDs at the end of their group.
//
// Note: the IDs of the earlier repository are not available. This list is new, so
// sessions saved with the earlier version do not restore their values (see NEXT_STEPS.md).
namespace hordak::params::id
{
    // Input and output stages.
    inline constexpr const char* inputGain  = "inputGain";
    inline constexpr const char* outputGain = "outputGain";
}
