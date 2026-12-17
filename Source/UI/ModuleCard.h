#pragma once

#include <JuceHeader.h>

#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "ControlLayout.h"
#include "CustomKnob.h"
#include "HardwareSwitch.h"
#include "ValveLamp.h"
#include "VuMeter.h"

namespace hordak::ui
{

//==============================================================================
// One module, as a unit of the rack: a 19-inch faceplate one rack unit high. At the left, the name and the ON switch; then the
// module's controls in one row, each in its share of the width by its weight. A unit on the MODULES page also has a VU meter at
// the right end, and a tube module has its valve lamp beside the meter. The unit keeps its proportions at any window size.
class ModuleCard final : public juce::Component
{
public:
    ModuleCard (juce::AudioProcessorValueTreeState& apvts, const PanelSpec& spec, Page page, MidiLearnTarget& midi);
    ~ModuleCard() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Visits every knob of the module, for the rings and the tooltips.
    void forEachKnob (const std::function<void (CustomKnob&)>& visit);

    // Moves the VU needle, and a tube module's valve lamp, from the module's stage level (see dsp::StageLevels), by the time since
    // the last call. The ON switch decides: while it is off the valve is dark and the needle rests at the bottom of the scale. A unit
    // with no meter ignores the call.
    void refreshMeter (const std::function<float (hordak::dsp::MeteredStage)>& meanSquareOf, double elapsedSeconds);

    bool hasMeter() const noexcept { return meterStage.has_value(); }
    bool hasValve() const noexcept { return valve != nullptr; }
    bool isSwitchedOn() const noexcept;
    float getNeedleVu() const noexcept;
    float getValveGlow() const noexcept;

private:
    struct Control
    {
        ControlSpec spec;

        std::unique_ptr<CustomKnob> knob;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::Label> caption;
        std::unique_ptr<HardwareSwitch> button;

        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttachment;
        std::unique_ptr<juce::ParameterAttachment> triggerAttachment;
    };


    void layoutControls (juce::Rectangle<int> area);
    void placeControl (Control& control, juce::Rectangle<int> cell);

    juce::String title;
    Page page;
    juce::Image faceplateTexture;   // the brushed metal, made for the unit's size

    std::vector<std::unique_ptr<Control>> controls;   // the row, from left to right
    std::unique_ptr<HardwareSwitch> led;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ledAttachment;
    std::atomic<float>* switchValue = nullptr;   // the ON switch's parameter (1 when on); the valve and the meter read it, not the button

    std::optional<hordak::dsp::MeteredStage> meterStage;   // the stage whose level the VU meter shows; none when the unit has no meter
    std::unique_ptr<ValveLamp> valve;
    std::unique_ptr<VuMeter> vu;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModuleCard)
};

} // namespace hordak::ui
