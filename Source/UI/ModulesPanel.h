#pragma once

#include "PanelBase.h"

namespace hordak::ui
{

// The MODULES page: NOISE, SATURATION, DIGITAL, CODEC, PREAMP, SPACE, DELAY and COMPRESSOR. Each unit has a VU meter, and the three
// tube modules (SATURATION, PREAMP and COMPRESSOR) also have a valve lamp beside it.
class ModulesPanel final : public PanelBase
{
public:
    ModulesPanel (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi)
        : PanelBase (Page::modules, "MODULES", apvts, midi)
    {
    }
};

} // namespace hordak::ui
