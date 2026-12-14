#pragma once

#include <functional>

#include "MachinePanel.h"
#include "PanelBase.h"

namespace hordak::ui
{

// The VINYL page: SURFACE and RECORD, and under them, across the six units that are left, the machine: a tape deck and a
// turntable side by side. hostTempoBpm gives the host tempo (0 when the host gives none), which the tape deck's stop takes its
// length from. The colours come from the palette, like the other pages.
class VinylPanel final : public PanelBase
{
public:
    VinylPanel (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi, std::function<double()> hostTempoBpm)
        : PanelBase (Page::vinyl, "VINYL", apvts, midi, std::make_unique<MachinePanel> (apvts, std::move (hostTempoBpm)))
    {
    }
};

} // namespace hordak::ui
