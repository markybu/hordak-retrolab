#pragma once

#include "PanelBase.h"

namespace hordak::ui
{

// The MODULES page: NOISE, SATURATION, DIGITAL, CODEC, PREAMP and SPACE.
class ModulesPanel final : public PanelBase
{
public:
    ModulesPanel (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi)
        : PanelBase (Page::modules, "MODULES", apvts, midi)
    {
    }
};

} // namespace hordak::ui
