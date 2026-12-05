#include "PluginEditor.h"

namespace
{
const juce::Colour backgroundColour (0xff23241f);  // main background, from the palette
const juce::Colour creamColour (0xffded8c8);       // warm cream, from the palette
}

HordakRetroLabEditor::HordakRetroLabEditor (HordakRetroLabProcessor& audioProcessor)
    : AudioProcessorEditor (&audioProcessor)
{
    setResizable (true, true);
    setResizeLimits (1100, 696, 2400, 1600);
    setSize (1200, 756);

    title.setText ("HORDAK RETROLAB", juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setColour (juce::Label::textColourId, creamColour);
    addAndMakeVisible (title);
}

void HordakRetroLabEditor::paint (juce::Graphics& g)
{
    g.fillAll (backgroundColour);
}

void HordakRetroLabEditor::resized()
{
    title.setBounds (getLocalBounds());
}
