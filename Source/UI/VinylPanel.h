#pragma once

#include "PanelBase.h"

namespace hordak::ui
{

// The VINYL page: SURFACE and RECORD. Its colours come from the palette, like the other pages.
class VinylPanel final : public PanelBase
{
public:
    VinylPanel (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi)
        : PanelBase (Page::vinyl, "VINYL", apvts, midi)
    {
    }
};

} // namespace hordak::ui
