#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "CustomKnob.h"
#include "ControlLayout.h"

namespace hordak::ui
{

//==============================================================================
// One card of a page: a title, the module's ON switch at the top right, and rows of controls. Each control is placed by
// its row's layout, from the panel's proportions, so the card keeps its shape at any window size.
class ModuleCard final : public juce::Component
{
public:
    ModuleCard (juce::AudioProcessorValueTreeState& apvts, const PanelSpec& spec, Page page, MidiLearnTarget& midi);
    ~ModuleCard() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Visits every knob of the card, for the rings and the tooltips.
    void forEachKnob (const std::function<void (CustomKnob&)>& visit);

private:
    struct Control
    {
        ControlSpec spec;
        int row = 0;

        std::unique_ptr<CustomKnob> knob;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::Label> caption;
        std::unique_ptr<juce::TextButton> button;

        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttachment;
        std::unique_ptr<juce::ParameterAttachment> triggerAttachment;
    };

    class LedButton;

    void layoutRow (int rowIndex, const RowSpec& row, juce::Rectangle<float> area);
    void placeControl (Control& control, juce::Rectangle<float> cell);

    juce::String title;
    Page page;
    float pitchFraction = 0.2f;
    float headerHeight = 20.0f;
    juce::Image faceplateTexture;   // the brushed metal, made for the card's size

    std::vector<RowSpec> rows;
    std::vector<std::unique_ptr<Control>> controls;
    std::unique_ptr<LedButton> led;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ledAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModuleCard)
};

} // namespace hordak::ui
