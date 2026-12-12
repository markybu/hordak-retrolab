#pragma once

#include <JuceHeader.h>

#include "ControlLayout.h"

namespace hordak::ui
{

// What a knob's right-click menu asks of the plugin. The editor implements it through the processor; the tests use a stub.
class MidiLearnTarget
{
public:
    virtual ~MidiLearnTarget() = default;
    virtual void startMidiLearn (const juce::String& parameterId) = 0;
    virtual void cancelMidiLearn() = 0;
    virtual bool isMidiLearning (const juce::String& parameterId) const = 0;
    virtual int getMidiController (const juce::String& parameterId) const = 0;   // -1 when none
    virtual void clearMidiAssignment (const juce::String& parameterId) = 0;
};

//==============================================================================
// A rotary knob bound to one parameter. The label sits above the dial, the value text below it, in the parameter's units.
// The tooltip gives the same value, and the MIDI controller when there is one. A double click returns the knob to its
// default, and a right click opens the MIDI menu. A modulation ring pulses at the rate in use while the knob is on.
class CustomKnob final : public juce::Slider, private juce::Timer
{
public:
    CustomKnob (juce::AudioProcessorValueTreeState& apvts, const ControlSpec& spec, Page page, MidiLearnTarget& midi);
    ~CustomKnob() override;

    const juce::String& getParameterId() const noexcept { return parameterId; }

    // Turns the pulsing ring on or off. rateHz is the modulation's rate in use, in Hz.
    void setModulation (bool active, double rateHz);

    // Brings the value text and the tooltip up to date, with the current controller.
    void refreshText();

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& event) override;

private:
    void timerCallback() override;
    void showMenu();

    juce::String parameterId;
    juce::String label;
    Format format;
    Page page;
    MidiLearnTarget& midi;
    juce::String shownText;

    bool modulated = false;
    double modulationRateHz = 0.0;

    // Declared last, so that it is destroyed first.
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CustomKnob)
};

} // namespace hordak::ui
