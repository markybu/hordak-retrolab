#pragma once

#include "PanelBase.h"

namespace hordak::ui
{

// The TAPE page: WOW & FLUTTER, WEAR, MECHANICS, TAPE STOP, TAPE FILTER, MAGNETIC LOSS, STEREO and MASTER.
class TapePanel final : public PanelBase
{
public:
    TapePanel (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi)
        : PanelBase (Page::tape, "TAPE", apvts, midi)
    {
    }
};

} // namespace hordak::ui
