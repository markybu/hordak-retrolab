#include "HardwareSwitch.h"

namespace hordak::ui
{

namespace
{
// The parts of a switch, as colours of their own. The bezel is a steel plate, the well a dark recess, and the cap a pale face
// with its side. Lit, the face takes the page's accent.
const juce::Colour bezelTop (0xff9a9687);
const juce::Colour bezelBottom (0xff2d2b25);
const juce::Colour wellColour (0xff0c0b08);
const juce::Colour capSide (0xff4d493f);
const juce::Colour unlitTop (0xfff3ecd8);
const juce::Colour unlitBottom (0xffc7bfa6);
const juce::Colour unlitLegend (0xff2a2418);
const juce::Colour litLegend (0xff24160a);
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

void HardwareSwitch::setMidiLearn (MidiLearnTarget& target, const juce::String& parameterId)
{
    midi = &target;
    midiParameterId = parameterId;
}

void HardwareSwitch::mouseDown (const juce::MouseEvent& event)
{
    if (midi != nullptr && event.mods.isPopupMenu())
    {
        // The menu replaces the click: a right click does not toggle the switch.
        showSwitchMidiMenu (*this, *midi, midiParameterId);
        return;
    }

    Button::mouseDown (event);
}

juce::String HardwareSwitch::getTooltip()
{
    return midi != nullptr ? switchMidiTooltip (*midi, midiParameterId) : juce::String();
}

void HardwareSwitch::paintButton (juce::Graphics& g, bool isMouseOverButton, bool isButtonDown)
{
    const auto area = getLocalBounds().toFloat().reduced (1.0f);
    const auto lit = getToggleState();
    const auto pressed = lit || isButtonDown;   // a lit switch stays held in, as a latching push-button does
    const auto corner = juce::jmin (area.getWidth(), area.getHeight()) * 0.16f;
    const auto lift = isMouseOverButton ? 0.08f : 0.0f;

    // The bezel: a steel plate, lighter at the top, with a dark edge all round.
    g.setGradientFill (juce::ColourGradient (bezelTop, area.getX(), area.getY(), bezelBottom, area.getX(), area.getBottom(), false));
    g.fillRoundedRectangle (area, corner + 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (area, corner + 1.5f, 1.0f);

    // The well: the dark recess that the cap sits in.
    g.setColour (wellColour);
    g.fillRoundedRectangle (area.reduced (2.0f), corner);

    // The cap. Its side shows as thickness while the switch stands up, and the cap sinks a little when it is held in.
    const auto face = area.reduced (4.0f).translated (0.0f, pressed ? 1.5f : 0.0f);

    if (! pressed)
    {
        g.setColour (capSide);
        g.fillRoundedRectangle (face.translated (0.0f, 2.0f), corner);
    }

    // Lit, the face throws its light a little way into the well.
    if (lit)
    {
        g.setColour (accent.withAlpha (0.35f));
        g.fillRoundedRectangle (face.expanded (1.5f), corner + 1.5f);
    }

    // The face: pale when off, the accent when on, and a little lighter under the mouse.
    const auto faceTop = lit ? accent.brighter (0.5f) : unlitTop;
    const auto faceBottom = lit ? accent : unlitBottom;

    g.setGradientFill (juce::ColourGradient (faceTop.brighter (lift), face.getX(), face.getY(),
                                             faceBottom.brighter (lift * 0.5f), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle (face, corner);

    // An edge of light along the top of the face, and a dark outline all round it.
    g.setColour (juce::Colours::white.withAlpha (lit ? 0.3f : 0.6f));
    g.drawLine (face.getX() + corner, face.getY() + 0.8f, face.getRight() - corner, face.getY() + 0.8f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawRoundedRectangle (face, corner, 1.0f);

    // The legend, printed on the face.
    g.setColour (lit ? litLegend : unlitLegend);
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (8.0f, face.getHeight() * 0.36f)).withStyle ("Bold")));
    g.drawFittedText (getButtonText().toUpperCase(), face.reduced (face.getWidth() * 0.06f, face.getHeight() * 0.14f).toNearestInt(),
                      juce::Justification::centred, 1);
}

} // namespace hordak::ui
