#pragma once

#include <JuceHeader.h>

#include <atomic>
#include <functional>
#include <memory>

#include "MachineMotion.h"

namespace hordak::ui
{

namespace machine
{

// The units the machine takes on the VINYL page: the six under SURFACE and RECORD.
constexpr int unitsHeld = 6;

// The parts of the machine, in its own coordinates, from its size. The tape deck is at the left, with the counter above its
// reels; the turntable is at the right. Each section has its title above its window, and the two windows share their top and foot.
struct Layout
{
    juce::Rectangle<int> deckTitle;
    juce::Rectangle<int> deckWindow;    // the recess of the tape deck, which holds the counter and the reels
    juce::Rectangle<int> counter;       // in the top of the deck window
    juce::Rectangle<int> reels;         // the reels and the head, under the counter
    juce::Rectangle<int> tableTitle;
    juce::Rectangle<int> tableWindow;   // the recess of the turntable, which holds the platter and the tonearm
    int divider = 0;                    // the x of the line between the two sections
};

Layout layoutFor (juce::Rectangle<int> area);

} // namespace machine

//==============================================================================
// The VINYL page's six units under SURFACE and RECORD, as one faceplate: a tape deck at the left and a turntable at the right.
// The machine shows motion only. Each time it moves on, it reads the RECORD's Spin Down switch and speed, the TAPE STOP switch
// and length, and the host tempo, and turns its parts on the same curves and times as the DSP. Nothing in it changes the sound.
class MachinePanel final : public juce::Component, private juce::Timer
{
public:
    // hostTempoBpm gives the host tempo, or 0 when the host gives none.
    MachinePanel (juce::AudioProcessorValueTreeState& apvts, std::function<double()> hostTempoBpm);
    ~MachinePanel() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    class Reels;
    class Counter;
    class Turntable;

    void timerCallback() override;

    std::function<double()> hostTempo;
    std::atomic<float>* spinDown = nullptr;
    std::atomic<float>* spinLength = nullptr;
    std::atomic<float>* rpmChoice = nullptr;
    std::atomic<float>* tapeStopOn = nullptr;
    std::atomic<float>* tapeStopLength = nullptr;

    machine::Motion motion;
    double lastTick = 0.0;   // seconds, from the millisecond clock
    juce::Image faceplateTexture;

    std::unique_ptr<Reels> reels;
    std::unique_ptr<Counter> counter;
    std::unique_ptr<Turntable> turntable;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MachinePanel)
};

} // namespace hordak::ui
