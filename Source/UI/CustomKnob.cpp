#include "CustomKnob.h"

#include <cmath>

#include "ControlFormat.h"
#include "HordakLookAndFeel.h"

namespace hordak::ui
{

namespace
{

double defaultPlainValueOf (juce::AudioProcessorValueTreeState& apvts, const juce::String& parameterId)
{
    if (auto* parameter = apvts.getParameter (parameterId))
        return parameter->convertFrom0to1 (parameter->getDefaultValue());

    return 0.0;
}

} // namespace

CustomKnob::CustomKnob (juce::AudioProcessorValueTreeState& apvts, const ControlSpec& spec, Page pageToShow, MidiLearnTarget& target)
    : parameterId (spec.parameterId),
      label (spec.label),
      format (spec.format),
      page (pageToShow),
      midi (target),
      attachment (apvts, spec.parameterId, *this)
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);

    setColour (juce::Slider::rotarySliderFillColourId, accentFor (page));
    setColour (juce::Slider::rotarySliderOutlineColourId, trackFor (page));

    setDoubleClickReturnValue (true, defaultPlainValueOf (apvts, parameterId));

    onValueChange = [this] { refreshText(); };
    refreshText();
}

CustomKnob::~CustomKnob()
{
    stopTimer();
}

bool CustomKnob::ringPulses (double rateHz) noexcept
{
    return rateHz <= maxPulseRateHz;
}

void CustomKnob::setModulation (bool active, double rateHz)
{
    modulationRateHz = rateHz;

    // A ring that pulses faster than about 2 Hz looks like flicker, so a faster one is drawn steady and the timer stops.
    const auto pulsing = active && ringPulses (rateHz);

    if (active == modulated && pulsing == modulatedPulsing)
        return;

    modulated = active;
    modulatedPulsing = pulsing;

    if (modulatedPulsing)
        startTimerHz (30);
    else
        stopTimer();

    repaint();
}

void CustomKnob::timerCallback()
{
    repaint();
}

void CustomKnob::refreshText()
{
    auto text = label;
    const auto valueText = formatValue (format, getValue());

    if (valueText.isNotEmpty())
        text += ": " + valueText;

    const auto controller = midi.getMidiController (parameterId);

    if (controller >= 0)
        text += "   |   CC " + juce::String (controller);

    if (midi.isMidiLearning (parameterId))
        text += "   |   MIDI Learn: move a controller";

    setTooltip (text);

    if (valueText != shownText)
    {
        shownText = valueText;
        repaint();
    }
}

void CustomKnob::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    // The layout was designed at 1200 px wide. The knob keeps its proportions as the window is zoomed or resized, and it
    // stops growing at a limit, so that a wide cell does not make its knob larger than the others.
    const auto scale = juce::jmax (0.6f, static_cast<float> (getTopLevelComponent()->getWidth()) / 1200.0f);
    const auto labelHeight = juce::jmin (juce::jmax (11.0f, area.getHeight() * 0.14f), 14.0f * scale);
    const auto labelArea = area.removeFromTop (labelHeight);
    const auto valueArea = area.removeFromBottom (labelHeight);

    // The dial is a square in the middle, as large as the space allows, up to the limit.
    const auto side = juce::jmin (juce::jmin (area.getWidth(), area.getHeight()) * 0.82f, 52.0f * scale);
    const auto dial = juce::Rectangle<float> (side, side).withCentre (area.getCentre());

    if (modulated)
    {
        // A steady ring is drawn at a middle strength. A pulsing one fades in and out at its rate.
        auto strength = 0.6f;

        if (modulatedPulsing)
        {
            const auto phase = std::sin (juce::MathConstants<double>::twoPi * modulationRateHz * juce::Time::getMillisecondCounterHiRes() * 0.001);
            strength = 0.2f + 0.8f * static_cast<float> (0.5 + 0.5 * phase);
        }

        g.setColour (accentFor (page).withAlpha (strength));
        g.drawEllipse (dial.expanded (side * 0.07f), juce::jmax (1.5f, side * 0.03f));
    }

    const auto rotary = getRotaryParameters();

    getLookAndFeel().drawRotarySlider (g,
                                       juce::roundToInt (dial.getX()), juce::roundToInt (dial.getY()),
                                       juce::roundToInt (dial.getWidth()), juce::roundToInt (dial.getHeight()),
                                       static_cast<float> (valueToProportionOfLength (getValue())),
                                       rotary.startAngleRadians, rotary.endAngleRadians, *this);

    g.setColour (palette::cream.withAlpha (0.85f));
    g.setFont (juce::Font (juce::FontOptions (labelHeight * 0.8f)));
    g.drawFittedText (label, labelArea.toNearestInt(), juce::Justification::centred, 1);

    g.setColour (palette::cream);
    g.setFont (juce::Font (juce::FontOptions (labelHeight * 0.8f).withStyle ("Bold")));
    g.drawFittedText (shownText, valueArea.toNearestInt(), juce::Justification::centred, 1);
}

void CustomKnob::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        showMenu();
        return;
    }

    Slider::mouseDown (event);
}

void CustomKnob::showMenu()
{
    const auto learning = midi.isMidiLearning (parameterId);
    const auto controller = midi.getMidiController (parameterId);

    juce::PopupMenu menu;
    menu.addItem (1, learning ? "Cancel MIDI Learn" : "MIDI Learn");
    menu.addItem (2, "Clear MIDI", controller >= 0);
    menu.addSeparator();
    menu.addItem (3, controller >= 0 ? "Mapped to CC " + juce::String (controller) : "No controller assigned", false, false);

    juce::Component::SafePointer<CustomKnob> safe (this);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int result)
    {
        if (safe == nullptr)
            return;

        if (result == 1)
        {
            if (safe->midi.isMidiLearning (safe->parameterId))
                safe->midi.cancelMidiLearn();
            else
                safe->midi.startMidiLearn (safe->parameterId);
        }
        else if (result == 2)
        {
            safe->midi.clearMidiAssignment (safe->parameterId);
        }

        safe->refreshText();
    });
}

} // namespace hordak::ui
