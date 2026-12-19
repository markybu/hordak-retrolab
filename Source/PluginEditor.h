#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"
#include "UI/ControlPages.h"
#include "UI/CorrelationMeter.h"
#include "UI/FooterBar.h"
#include "UI/GlobalBar.h"
#include "UI/HordakLookAndFeel.h"
#include "UI/MeterComponent.h"
#include "UI/TopBar.h"

//==============================================================================
// The window only arranges its parts in proportion to its size: the top bar, the two meters with the pages between them,
// the global bar and the footer. Each part lays out its own controls. The timer moves the live values (peaks, modulation
// rates, MIDI tooltips) into them.
class HordakRetroLabEditor final : public juce::AudioProcessorEditor,
                                   private juce::Timer,
                                   private hordak::ui::MidiLearnTarget
{
public:
    explicit HordakRetroLabEditor (HordakRetroLabProcessor&);
    ~HordakRetroLabEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    void startMidiLearn (const juce::String& parameterId) override;
    void cancelMidiLearn() override;
    bool isMidiLearning (const juce::String& parameterId) const override;
    int getMidiController (const juce::String& parameterId) const override;
    int getMidiNote (const juce::String& parameterId) const override;
    void clearMidiAssignment (const juce::String& parameterId) override;

    void zoomTo (int percent);
    void fitToWidth();
    void applyStandaloneWindowIcon();

    HordakRetroLabProcessor& plugin;
    bool windowIconApplied = false;
    hordak::ui::HordakLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltips;

    hordak::ui::TopBar topBar;
    hordak::ui::MeterComponent inMeter;
    hordak::ui::MeterComponent outMeter;
    hordak::ui::CorrelationMeter correlationMeter;
    hordak::ui::ControlPages pages;
    hordak::ui::GlobalBar globals;
    hordak::ui::FooterBar footer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HordakRetroLabEditor)
};
