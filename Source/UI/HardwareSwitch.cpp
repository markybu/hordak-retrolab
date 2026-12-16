#include "HardwareSwitch.h"

namespace hordak::ui
{

namespace
{
// The parts of a switch, as colours of their own. The cap is a warm grey plastic. The lens takes the page's accent when the
// switch is on, and is a light grey when it is off, so that the legend reads in both states.
const juce::Colour bezelColour (0xff15160f);
const juce::Colour capTop (0xff837e6e);
const juce::Colour capBottom (0xff524e43);
const juce::Colour pressedCapTop (0xff66614f);
const juce::Colour pressedCapBottom (0xff3c3930);
const juce::Colour unlitLensColour (0xff7b7663);
const juce::Colour unlitLegend (0xfff3eddb);
const juce::Colour litLegend (0xff26170b);
} // namespace

HardwareSwitch::HardwareSwitch (const juce::String& legend)
    : juce::Button (legend)
{
    setButtonText (legend);
    setClickingTogglesState (true);
}

void HardwareSwitch::setAccent (juce::Colour newAccent)
{
    accent = newAccent;
    repaint();
}

void HardwareSwitch::paintButton (juce::Graphics& g, bool isMouseOverButton, bool isButtonDown)
{
    const auto area = getLocalBounds().toFloat().reduced (1.0f);
    const auto lit = getToggleState();
    const auto pressed = lit || isButtonDown;
    const auto corner = juce::jmin (area.getWidth(), area.getHeight()) * 0.18f;
    const auto lift = isMouseOverButton ? 0.08f : 0.0f;

    // The bezel: the dark hole the cap sits in, with a lip of light along its foot.
    g.setColour (bezelColour);
    g.fillRoundedRectangle (area, corner + 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (area.translated (0.0f, 1.0f), corner + 2.0f, 1.0f);

    // The cap. It sits a pixel lower while it is on or pressed, and lightens a little under the mouse.
    const auto cap = area.reduced (2.0f).translated (0.0f, pressed ? 1.0f : 0.0f);

    g.setGradientFill (juce::ColourGradient ((pressed ? pressedCapTop : capTop).brighter (lift), cap.getX(), cap.getY(),
                                             pressed ? pressedCapBottom : capBottom, cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle (cap, corner);

    // An edge of light along the top of the cap, and a dark edge all round it.
    g.setColour (juce::Colours::white.withAlpha (pressed ? 0.05f : 0.22f));
    g.drawLine (cap.getX() + corner, cap.getY() + 0.5f, cap.getRight() - corner, cap.getY() + 0.5f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (cap, corner, 1.0f);

    // The lens, with the legend on it. Lit, it glows in the page's accent; unlit, it is a light grey.
    const auto lens = cap.reduced (cap.getWidth() * 0.08f, cap.getHeight() * 0.18f);
    const auto lensCorner = juce::jmin (lens.getWidth(), lens.getHeight()) * 0.22f;

    if (lit)
    {
        g.setColour (accent.withAlpha (0.30f));
        g.fillRoundedRectangle (lens.expanded (2.5f), lensCorner + 2.0f);

        g.setGradientFill (juce::ColourGradient (accent.brighter (0.45f), lens.getX(), lens.getY(),
                                                 accent.darker (0.05f), lens.getX(), lens.getBottom(), false));
        g.fillRoundedRectangle (lens, lensCorner);
    }
    else
    {
        g.setColour (unlitLensColour.brighter (lift));
        g.fillRoundedRectangle (lens, lensCorner);
    }

    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRoundedRectangle (lens, lensCorner, 0.8f);

    g.setColour (lit ? litLegend : unlitLegend);
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (8.0f, lens.getHeight() * 0.62f)).withStyle ("Bold")));
    g.drawFittedText (getButtonText().toUpperCase(), lens.reduced (lens.getWidth() * 0.06f, 0.0f).toNearestInt(),
                      juce::Justification::centred, 1);
}

} // namespace hordak::ui
