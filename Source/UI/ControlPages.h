#pragma once

#include <JuceHeader.h>

#include <functional>

#include "CustomKnob.h"
#include "ModulesPanel.h"
#include "TapePanel.h"
#include "VinylPanel.h"

namespace hordak::ui
{

//==============================================================================
// The three pages, MODULES, TAPE and VINYL, in one tab strip. The strip is created with the first page selected.
class ControlPages final : public juce::Component
{
public:
    // hostTempoBpm gives the host tempo for the VINYL page's tape deck (0 when the host gives none).
    ControlPages (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi, std::function<double()> hostTempoBpm);
    ~ControlPages() override;

    void resized() override;

    // Dims all three pages together while the plugin is bypassed.
    void setBypassed (bool shouldDim);

    void forEachKnob (const std::function<void (CustomKnob&)>& visit);

    // Moves the VU meters and valve lamps from the stage levels. Only the MODULES page has them.
    void refreshMeters (const std::function<float (hordak::dsp::MeteredStage)>& meanSquareOf, double elapsedSeconds);

    juce::TabbedComponent& getTabs() noexcept { return tabs; }

private:
    ModulesPanel modules;
    TapePanel tape;
    VinylPanel vinyl;
    juce::TabbedComponent tabs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ControlPages)
};

} // namespace hordak::ui
