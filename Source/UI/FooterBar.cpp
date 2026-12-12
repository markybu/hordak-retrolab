#include "FooterBar.h"

#include "HordakLookAndFeel.h"

namespace hordak::ui
{

namespace
{

// The arrow of "Copy A -> B", written in UTF-8 so that the source stays plain ASCII.
juce::String copyText (const char* from, const char* to)
{
    return juce::String (from) + " " + juce::String::fromUTF8 ("\xe2\x86\x92") + " " + juce::String (to);
}

} // namespace

FooterBar::FooterBar (HordakRetroLabProcessor& owner, std::function<void (int)> zoomToPercent, std::function<void()> fitToWidth)
    : processor (owner),
      zoomTo (std::move (zoomToPercent)),
      fitWindow (std::move (fitToWidth))
{
    copyAtoB.setButtonText (copyText ("Copy A", "B"));
    copyBtoA.setButtonText (copyText ("Copy B", "A"));
    clearMidi.setButtonText ("Clear MIDI Map");
    zoom100.setButtonText ("100%");
    zoom125.setButtonText ("125%");
    zoom150.setButtonText ("150%");
    fit.setButtonText (juce::String::fromUTF8 ("Ajustar \xc3\xa0 janela"));

    morphA.setText ("A", juce::dontSendNotification);
    morphB.setText ("B", juce::dontSendNotification);
    morphA.setJustificationType (juce::Justification::centred);
    morphB.setJustificationType (juce::Justification::centred);
    morphA.setColour (juce::Label::textColourId, palette::cream);
    morphB.setColour (juce::Label::textColourId, palette::cream);

    morph.setSliderStyle (juce::Slider::LinearHorizontal);
    morph.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    morph.setRange (0.0, 1.0, 0.001);
    morph.setColour (juce::Slider::trackColourId, palette::copper);
    morph.setColour (juce::Slider::backgroundColourId, palette::fieldBackground);
    morph.setColour (juce::Slider::thumbColourId, palette::cream);

    copyAtoB.onClick = [this]
    {
        processor.copySnapshot (0, 1);
        refresh();
    };

    copyBtoA.onClick = [this]
    {
        processor.copySnapshot (1, 0);
        refresh();
    };

    morph.onValueChange = [this]
    {
        processor.morphSnapshots (static_cast<float> (morph.getValue()));
    };

    clearMidi.onClick = [this]
    {
        processor.clearAllMidiAssignments();
    };

    zoom100.onClick = [this] { if (zoomTo) zoomTo (100); };
    zoom125.onClick = [this] { if (zoomTo) zoomTo (125); };
    zoom150.onClick = [this] { if (zoomTo) zoomTo (150); };
    fit.onClick = [this] { if (fitWindow) fitWindow(); };

    for (auto* component : { static_cast<juce::Component*> (&copyAtoB), static_cast<juce::Component*> (&copyBtoA),
                             static_cast<juce::Component*> (&morphA), static_cast<juce::Component*> (&morphB),
                             static_cast<juce::Component*> (&morph), static_cast<juce::Component*> (&clearMidi),
                             static_cast<juce::Component*> (&zoom100), static_cast<juce::Component*> (&zoom125),
                             static_cast<juce::Component*> (&zoom150), static_cast<juce::Component*> (&fit) })
        addAndMakeVisible (component);

    refresh();
}

FooterBar::~FooterBar() = default;

void FooterBar::resized()
{
    const auto area = getLocalBounds().toFloat().reduced (static_cast<float> (getWidth()) * 0.01f, static_cast<float> (getHeight()) * 0.1f);
    const auto width = area.getWidth();
    const auto x = [&area, width] (float fraction) { return area.getX() + width * fraction; };
    const auto place = [&area, &x] (juce::Component& component, float from, float to)
    {
        component.setBounds (juce::Rectangle<float> (x (from), area.getY(), x (to) - x (from), area.getHeight()).toNearestInt());
    };

    place (copyAtoB, 0.0f, 0.10f);
    place (copyBtoA, 0.105f, 0.205f);
    place (morphA, 0.22f, 0.245f);
    place (morph, 0.25f, 0.47f);
    place (morphB, 0.475f, 0.50f);
    place (clearMidi, 0.53f, 0.66f);
    place (zoom100, 0.70f, 0.765f);
    place (zoom125, 0.77f, 0.835f);
    place (zoom150, 0.84f, 0.905f);
    place (fit, 0.91f, 1.0f);
}

void FooterBar::refresh()
{
    // While a morph runs, the slider stays where the user left it.
    if (processor.isMorphing())
        return;

    morph.setValue (processor.getActiveSnapshot() == 0 ? 0.0 : 1.0, juce::dontSendNotification);
}

} // namespace hordak::ui
