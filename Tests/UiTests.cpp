// Unit tests for the interface's data and logic (phase 5): the layout shows each of the 120 parameters once, every control
// has the parameter type it needs, the value text matches the screenshots, the A and B slots keep separate settings, and
// the meters jump up and fall at their set rate. The window itself is checked by eye, against Docs/reference.

#include <JuceHeader.h>

#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Presets/FactoryPresets.h"
#include "UI/ControlFormat.h"
#include "UI/ControlLayout.h"
#include "UI/ControlPages.h"
#include "UI/CustomKnob.h"
#include "UI/FactoryPresetBrowser.h"
#include "UI/MeterBallistics.h"
#include "UI/SnapshotSlots.h"

namespace
{

using hordak::ui::ControlKind;
using hordak::ui::ControlSpec;
using hordak::ui::Format;
using hordak::ui::Page;

// Minimal processor, only so that an AudioProcessorValueTreeState can be created.
class UiTestHost final : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "UI test host"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    using juce::AudioProcessor::processBlock;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

// Stands in for the editor's MIDI learn: no controller is ever assigned, so every knob reports none.
class NoMidi final : public hordak::ui::MidiLearnTarget
{
public:
    void startMidiLearn (const juce::String&) override {}
    void cancelMidiLearn() override {}
    bool isMidiLearning (const juce::String&) const override { return false; }
    int getMidiController (const juce::String&) const override { return -1; }
    void clearMidiAssignment (const juce::String&) override {}
};

// Every parameter ID the interface shows: the module switches and controls of all three pages, the bottom bar and Bypass.
std::vector<std::string> interfaceIds()
{
    std::vector<std::string> ids;

    const auto addPanels = [&ids] (const std::vector<hordak::ui::PanelSpec>& panels)
    {
        for (const auto& panel : panels)
        {
            if (panel.ledParameterId != nullptr)
                ids.emplace_back (panel.ledParameterId);

            for (const auto& row : panel.rows)
                for (const auto& control : row.controls)
                    ids.emplace_back (control.parameterId);
        }
    };

    addPanels (hordak::ui::panelsOf (Page::modules));
    addPanels (hordak::ui::panelsOf (Page::tape));
    addPanels (hordak::ui::panelsOf (Page::vinyl));

    for (const auto& control : hordak::ui::globalControls())
        ids.emplace_back (control.parameterId);

    ids.emplace_back (hordak::ui::bypassControl().parameterId);

    return ids;
}

// A knob takes a float or a whole-number parameter (Year is whole), a combo box a choice and a toggle a boolean.
bool kindMatches (const ControlSpec& control, const juce::RangedAudioParameter* parameter)
{
    switch (control.kind)
    {
        case ControlKind::knob:
            return dynamic_cast<const juce::AudioParameterFloat*> (parameter) != nullptr
                || dynamic_cast<const juce::AudioParameterInt*> (parameter) != nullptr;

        case ControlKind::combo:
            return dynamic_cast<const juce::AudioParameterChoice*> (parameter) != nullptr;

        case ControlKind::toggle:
            return dynamic_cast<const juce::AudioParameterBool*> (parameter) != nullptr;

        case ControlKind::trigger:
            return dynamic_cast<const juce::AudioParameterFloat*> (parameter) != nullptr;
    }

    return false;
}

bool nearlyEqual (float a, float b)
{
    return std::abs (a - b) < 1.0e-4f;
}

//==============================================================================
class UiTests final : public juce::UnitTest
{
public:
    UiTests() : juce::UnitTest ("Interface data and logic", "Hordak UI") {}

    void runTest() override
    {
        beginTest ("the interface shows each of the 120 parameters exactly once");
        {
            const auto ids = interfaceIds();
            const std::set<std::string> unique (ids.begin(), ids.end());

            expectEquals (static_cast<int> (ids.size()), 120, "the pages, the bottom bar and Bypass");
            expectEquals (static_cast<int> (unique.size()), static_cast<int> (ids.size()), "no ID appears twice");

            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());

            expectEquals (host.getParameters().size(), 120, "the layout registers 120 parameters");

            for (const auto& id : ids)
                expect (apvts.getParameter (juce::String (id)) != nullptr, juce::String (id) + " is in the layout");
        }

        beginTest ("each control has the parameter type it needs");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());

            for (const auto page : { Page::modules, Page::tape, Page::vinyl })
            {
                for (const auto& panel : hordak::ui::panelsOf (page))
                {
                    if (panel.ledParameterId != nullptr)
                        expect (dynamic_cast<const juce::AudioParameterBool*> (apvts.getParameter (panel.ledParameterId)) != nullptr,
                                juce::String (panel.ledParameterId) + " is a module switch");

                    for (const auto& row : panel.rows)
                        for (const auto& control : row.controls)
                            expect (kindMatches (control, apvts.getParameter (control.parameterId)),
                                    juce::String (control.parameterId) + " has the type of its control");
                }
            }

            for (const auto& control : hordak::ui::globalControls())
                expect (kindMatches (control, apvts.getParameter (control.parameterId)),
                        juce::String (control.parameterId) + " has the type of its control");

            expect (kindMatches (hordak::ui::bypassControl(), apvts.getParameter (hordak::ui::bypassControl().parameterId)),
                    "Bypass is a toggle");
        }

        beginTest ("the pages have their panels: six on MODULES in three columns, eight on TAPE in four, two on VINYL in two");
        {
            expectEquals (static_cast<int> (hordak::ui::panelsOf (Page::modules).size()), 6);
            expectEquals (static_cast<int> (hordak::ui::panelsOf (Page::tape).size()), 8);
            expectEquals (static_cast<int> (hordak::ui::panelsOf (Page::vinyl).size()), 2, "SURFACE and RECORD");
            expectEquals (hordak::ui::columnsOf (Page::modules), 3);
            expectEquals (hordak::ui::columnsOf (Page::tape), 4);
            expectEquals (hordak::ui::columnsOf (Page::vinyl), 2);
            expectEquals (static_cast<int> (hordak::ui::globalControls().size()), 7);

            for (const auto page : { Page::modules, Page::tape, Page::vinyl })
                for (const auto& panel : hordak::ui::panelsOf (page))
                {
                    expect (! panel.rows.empty(), juce::String (panel.title) + " has rows");

                    for (const auto& row : panel.rows)
                    {
                        expect (! row.controls.empty(), juce::String (panel.title) + " has a row without controls");

                        if (row.layout == hordak::ui::RowLayout::spread)
                            for (const auto& control : row.controls)
                                expect (control.weight > 0, juce::String (control.parameterId) + " has no weight");
                    }
                }
        }

        beginTest ("the value text matches the screenshots");
        {
            const auto check = [this] (Format format, double value, const char* expected)
            {
                const auto text = hordak::ui::formatValue (format, value);
                expect (text == expected, "value " + juce::String (value, 3) + " should read \"" + expected
                                              + "\" but reads \"" + text + "\"");
            };

            check (Format::percent, 50.0, "50 %");
            check (Format::percent, 99.96, "100 %");
            check (Format::percent, 0.0, "0 %");
            check (Format::percent, 200.0, "200 %");
            check (Format::percentBipolar, 20.0, "+20 %");
            check (Format::percentBipolar, -20.0, "-20 %");
            check (Format::percentBipolar, 0.0, "0 %");
            check (Format::decibel, 6.0, "6.0 dB");
            check (Format::decibel, 0.0, "0.0 dB");
            check (Format::decibel, -0.01, "0.0 dB");
            check (Format::decibel, -12.345, "-12.3 dB");
            check (Format::hertz, 20.0, "20 Hz");
            check (Format::hertz, 999.0, "999 Hz");
            check (Format::hertz, 1000.0, "1.0 kHz");
            check (Format::hertz, 20000.0, "20.0 kHz");
            check (Format::hertzOneDecimal, 9.0, "9.0 Hz");
            check (Format::kiloHertzRate, 48.0, "48.0 kHz");
            check (Format::milliseconds, 10.0, "10 ms");
            check (Format::bits, 16.0, "16 bit");
            check (Format::bpm, 120.0, "120 BPM");
            check (Format::tilt, 0.0, "Flat");
            check (Format::tilt, 30.0, "+30 %");
            check (Format::tilt, -30.0, "-30 %");
            check (Format::year, 1957.0, "1957");
            check (Format::year, 1920.0, "1920");
            check (Format::plain, 1.0, "");
        }

        beginTest ("A and B keep separate settings, and B starts as a copy of A");
        {
            int live = 5;
            hordak::ui::SnapshotSlots<int> slots ([&live] { return live; },
                                                  [&live] (const int& value) { live = value; });
            slots.reset();
            expectEquals (slots.getActive(), 0, "A is active after a reset");

            live = 7;           // a change in A
            slots.select (1);   // stores 7 in A and restores B, which is still 5
            expectEquals (live, 5, "B holds the value it started with");
            expectEquals (slots.getActive(), 1);

            live = 9;           // a change in B
            slots.select (0);   // stores 9 in B and restores A, which is 7
            expectEquals (live, 7, "A kept its own change");

            slots.select (1);
            expectEquals (live, 9, "B kept its own change");

            slots.select (1);
            expectEquals (live, 9, "selecting the active slot changes nothing");

            slots.select (2);
            expectEquals (slots.getActive(), 1, "only slots 0 and 1 exist");
            expectEquals (live, 9);

            live = 3;
            slots.reset();
            expectEquals (slots.getActive(), 0);
            live = 4;
            slots.select (1);
            expectEquals (live, 3, "after a reset, B is a copy of the live state");
        }

        beginTest ("the copy buttons and the morph read the slots as they are stored");
        {
            int live = 5;
            hordak::ui::SnapshotSlots<int> slots ([&live] { return live; }, [&live] (const int& value) { live = value; });
            slots.reset();

            live = 8;                       // a change in A
            slots.copy (0, 1);              // copies A to B: the live state is stored in A first
            expectEquals (slots.stored (1), 8, "B takes a copy of A");
            expectEquals (live, 8, "copying onto the inactive slot leaves the live state alone");

            live = 2;
            slots.copy (1, 0);              // copies B into the active A: the live state takes B's value
            expectEquals (live, 8, "copying into the active slot changes the live state");

            slots.select (1);               // stores 8 in A and restores B
            live = 4;                       // a change in B
            slots.copy (1, 0);              // copies B into the inactive A: nothing is restored
            expectEquals (slots.stored (0), 4, "A takes the live B");
            expectEquals (live, 4, "copying from the active slot leaves it lit");

            slots.storeActive();
            expectEquals (slots.current (0), 4, "the inactive slot reads as stored");
            expectEquals (slots.current (1), 4, "the active slot reads the live state");

            slots.load (1, 10, 20);         // a saved state: A is 10, B is 20 and B is active
            expectEquals (slots.getActive(), 1);
            expectEquals (slots.stored (0), 10);
            expectEquals (slots.stored (1), 20);
            expectEquals (live, 4, "loading the slots does not touch the live state");

            slots.adopt (0);                // the live state already equals A: only the active slot moves
            expectEquals (slots.getActive(), 0);
            expectEquals (slots.stored (1), 20, "B is kept");
            expectEquals (live, 4, "adopting changes nothing live");
        }

        beginTest ("TestTabbedComponent_Switch");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());
            NoMidi midi;

            hordak::ui::ControlPages pages (apvts, midi);
            auto& tabs = pages.getTabs();

            juce::StringArray expectedNames;
            expectedNames.add ("MODULES");
            expectedNames.add ("TAPE");
            expectedNames.add ("VINYL");

            expectEquals (tabs.getNumTabs(), 3, "MODULES, TAPE and VINYL");
            expect (tabs.getTabNames() == expectedNames, "the tabs are in that order");
            expectEquals (tabs.getCurrentTabIndex(), 0, "MODULES is selected when the window opens");

            for (const int tab : { 1, 2, 0, 2, 1 })
            {
                tabs.setCurrentTabIndex (tab);
                expectEquals (tabs.getCurrentTabIndex(), tab, "switching to tab " + juce::String (tab));
            }

            // The tab strip and the page never overlap, from 100% up to the 200% zoom.
            for (const double scale : { 1.0, 1.25, 1.5, 2.0 })
            {
                pages.setBounds (0, 0, juce::roundToInt (1200.0 * scale), juce::roundToInt (756.0 * scale));

                const auto bar = tabs.getTabbedButtonBar().getBounds();
                const auto content = tabs.getCurrentContentComponent()->getBounds();
                expect (content.getY() >= bar.getBottom(), "no overlap at " + juce::String (scale * 100.0) + " %");
            }

            // Bypass dims all three pages together, and lifts them together.
            pages.setBypassed (true);
            for (int tab = 0; tab < 3; ++tab)
                expect (tabs.getTabContentComponent (tab)->getAlpha() < 0.5f, "tab " + juce::String (tab) + " is dimmed");

            pages.setBypassed (false);
            for (int tab = 0; tab < 3; ++tab)
                expect (tabs.getTabContentComponent (tab)->getAlpha() > 0.99f, "tab " + juce::String (tab) + " is lit");
        }

        beginTest ("the meter jumps up at once and falls at its set rate, to silence");
        {
            hordak::ui::MeterBallistics meter (30.0f);

            meter.update (-6.0f, 0.0f);
            expect (nearlyEqual (meter.getDb(), -6.0f), "a peak shows at once");

            meter.update (-100.0f, 0.1f);
            expect (nearlyEqual (meter.getDb(), -9.0f), "0.1 s at 30 dB per second is 3 dB");

            meter.update (-100.0f, 1.0f);
            expect (nearlyEqual (meter.getDb(), -39.0f), "a further second takes another 30 dB");

            meter.update (-20.0f, 0.0f);
            expect (nearlyEqual (meter.getDb(), -20.0f), "a new peak above the reading shows at once");

            meter.update (-100.0f, 10.0f);
            expect (nearlyEqual (meter.getDb(), hordak::ui::MeterBallistics::silenceDb), "the reading stops at silence");
        }

        beginTest ("a modulation ring pulses only while its rate is 2 Hz or less");
        {
            expect (hordak::ui::CustomKnob::ringPulses (0.8), "a slow wow ring pulses");
            expect (hordak::ui::CustomKnob::ringPulses (2.0), "2 Hz still pulses");
            expect (! hordak::ui::CustomKnob::ringPulses (2.5), "a faster ring stays steady");
            expect (! hordak::ui::CustomKnob::ringPulses (9.0), "the flutter default, 9 Hz, stays steady");
        }

        beginTest ("the preset browser steps through the presets, wraps at both ends, and ignores a bad index");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());
            hordak::ui::FactoryPresetBrowser browser (apvts);

            const auto count = static_cast<int> (hordak::presets::factoryPresets().size());
            expectEquals (browser.getSelectedIndex(), -1, "nothing is chosen when the browser opens");

            browser.step (-1);
            expectEquals (browser.getSelectedIndex(), count - 1, "back from nothing goes to the last preset");

            browser.step (1);
            expectEquals (browser.getSelectedIndex(), 0, "forward from the last preset wraps to the first");

            browser.step (-1);
            expectEquals (browser.getSelectedIndex(), count - 1, "back from the first wraps to the last");

            // The third preset sets the low-pass to 14 kHz.
            browser.select (2);
            expectEquals (browser.getSelectedIndex(), 2, "select chooses the preset");
            expectWithinAbsoluteError (apvts.getRawParameterValue (hordak::params::id::tapeFilterLowPass)->load(),
                                       14000.0f, 1.0f, "the preset sets the low-pass");

            browser.select (count);
            browser.select (-1);
            expectEquals (browser.getSelectedIndex(), 2, "an index outside the list is ignored");
        }
    }
};

//==============================================================================
UiTests uiTests;

} // namespace
