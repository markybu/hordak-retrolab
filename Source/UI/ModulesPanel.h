#pragma once

#include "PanelBase.h"

namespace hordak::ui
{

// The MODULES page: NOISE, SATURATION, DIGITAL, CODEC, PREAMP, SPACE, DELAY and COMPRESSOR. Each unit has a valve lamp and a VU meter.
class ModulesPanel final : public PanelBase
{
public:
    ModulesPanel (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi)
        : PanelBase (Page::modules, "MODULES", apvts, midi)
    {
    }
};

} // namespace hordak::ui
