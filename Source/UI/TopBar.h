#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"
#include "FactoryPresetBrowser.h"
#include "PresetBrowser.h"
#include "MidiLearnTarget.h"

namespace hordak::ui
{

//==============================================================================
// The BYPASS button. Its right click opens the MIDI menu, which learns the note that toggles the bypass.
class BypassButton final : public juce::TextButton
{
public:
    explicit BypassButton (MidiLearnTarget& target);

    void mouseDown (const juce::MouseEvent& event) override;
    juce::String getTooltip() override;

private:
    MidiLearnTarget& midi;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BypassButton)
};

//==============================================================================
// The strip across the top of the window: the Hordak Records logo, the name, the factory presets, the snapshot buttons A and B,
// and BYPASS.
class TopBar final : public juce::Component
{
public:
    explicit TopBar (HordakRetroLabProcessor& processor, MidiLearnTarget& midi);

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Brings the A and B buttons up to date with the active snapshot.
    void refresh();

private:
    HordakRetroLabProcessor& plugin;   // the processor that the Save and Open buttons write and read the sound of
    juce::Label title;
    BypassButton bypass;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    PresetBrowser presets;
    FactoryPresetBrowser factoryPresets;
    juce::TextButton saveButton { "SAVE" };
    juce::TextButton openButton { "OPEN" };
    std::unique_ptr<juce::FileChooser> fileChooser;   // open while a save or an open dialog is up

    void saveClicked();
    void openClicked();
    juce::Image logo;   // the Hordak Records logo, decoded once when the bar is made
    juce::Rectangle<int> logoArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopBar)
};

} // namespace hordak::ui
