#include "MachinePanel.h"

#include <cmath>

#include "../DSP/TapeStop.h"
#include "../DSP/VinylSettings.h"
#include "../Parameters/ParameterIDs.h"
#include "ControlLayout.h"
#include "HordakLookAndFeel.h"
#include "RackFaceplate.h"

namespace hordak::ui
{

namespace
{

// The colours of the machine. Its faceplate is the VINYL page's card colour; its windows are darker, as recesses in it.
const juce::Colour recessTop (0xff15100b);
const juce::Colour recessBottom (0xff1f1914);
const juce::Colour recessEdge (0xff3d2f23);
const juce::Colour tapePack (0xff2a1a0f);
const juce::Colour tapeLayer (0xff7a5234);
const juce::Colour tapeRun (0xff8a5a36);
const juce::Colour hubShade (0xff211c17);
const juce::Colour lcdGlass (0xff0d0a07);
const juce::Colour platterRim (0xff0a0806);
const juce::Colour platterLight (0xff2b251f);
const juce::Colour platterDark (0xff0f0c0a);
const juce::Colour labelInk (0xff2a1608);
const juce::Colour metalLight (0xffd9d4c3);
const juce::Colour armMetal (0xffb9b19c);

// The longest step the machine takes at once, in seconds, so that a pause in the timer does not jump the parts.
constexpr double longestStep = 0.1;
constexpr int tickRateHz = 30;

// A recess: a hollow in the faceplate, darker at its top than at its foot.
void paintRecess (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto corner = juce::jmin (area.getWidth(), area.getHeight()) * 0.025f;

    g.setGradientFill (juce::ColourGradient (recessTop, area.getX(), area.getY(), recessBottom, area.getX(), area.getBottom(), false));
    g.fillRoundedRectangle (area, corner);

    g.setColour (recessEdge);
    g.drawRoundedRectangle (area.reduced (0.5f), corner, 1.0f);
}

// A roll of tape on its hub, turned to the angle given. The wound tape shows as layers, and the hub's three spokes turn with it.
void paintReel (juce::Graphics& g, juce::Point<float> centre, float packRadius, float hubRadius, double angle)
{
    const auto pack = juce::Rectangle<float> (packRadius * 2.0f, packRadius * 2.0f).withCentre (centre);

    g.setColour (tapePack);
    g.fillEllipse (pack);

    g.setColour (tapeLayer.withAlpha (0.3f));

    for (int layer = 1; layer <= 3; ++layer)
    {
        const auto ringRadius = hubRadius + (packRadius - hubRadius) * static_cast<float> (layer) * 0.25f;
        g.drawEllipse (juce::Rectangle<float> (ringRadius * 2.0f, ringRadius * 2.0f).withCentre (centre), 1.0f);
    }

    g.setColour (metalLight.withAlpha (0.18f));
    g.drawEllipse (pack.reduced (0.75f), 1.5f);

    g.setColour (palette::knobBody);
    g.fillEllipse (juce::Rectangle<float> (hubRadius * 2.0f, hubRadius * 2.0f).withCentre (centre));

    g.setColour (hubShade);

    for (int spoke = 0; spoke < 3; ++spoke)
    {
        const auto spokeAngle = angle + static_cast<double> (spoke) * (machine::twoPi / 3.0);
        const juce::Point<float> direction (static_cast<float> (std::cos (spokeAngle)), static_cast<float> (std::sin (spokeAngle)));

        g.drawLine (juce::Line<float> (centre + direction * (hubRadius * 0.25f), centre + direction * (hubRadius * 0.92f)),
                    hubRadius * 0.3f);
    }

    g.setColour (metalLight);
    g.fillEllipse (juce::Rectangle<float> (hubRadius * 0.36f, hubRadius * 0.36f).withCentre (centre));
}

} // namespace

//==============================================================================
machine::Layout machine::layoutFor (juce::Rectangle<int> bounds)
{
    const auto width = static_cast<float> (bounds.getWidth());
    const auto height = static_cast<float> (bounds.getHeight());
    const auto ear = rack::earWidthFor (width);
    const auto gap = width * 0.018f;
    const auto margin = height * 0.045f;
    const auto titleBand = height * 0.085f;

    // The two sections share the width between the ears, with the divider at 60 % of it: the tape deck is the larger.
    const auto left = ear + gap;
    const auto right = width - ear - gap;
    const auto divider = left + (right - left) * 0.6f;
    const auto deckRight = divider - gap * 0.5f;
    const auto tableLeft = divider + gap * 0.5f;

    // The windows share their top and their foot, and the titles sit above them.
    const auto top = margin + titleBand;
    const auto bottom = height - margin;

    // The counter sits in the top of the deck window, and the reels are under it.
    const auto counterTop = top + height * 0.03f;
    const auto counterHeight = height * 0.1f;
    const auto counterArea = juce::Rectangle<float> ((deckRight - left) * 0.36f, counterHeight)
                                 .withCentre (juce::Point<float> ((left + deckRight) * 0.5f, counterTop + counterHeight * 0.5f));
    const auto reelsTop = counterTop + counterHeight + height * 0.03f;
    const auto reelsArea = juce::Rectangle<float>::leftTopRightBottom (left, reelsTop, deckRight, bottom - height * 0.03f);

    machine::Layout layout;
    layout.deckTitle = juce::Rectangle<float>::leftTopRightBottom (left, margin, deckRight, margin + titleBand).toNearestInt();
    layout.deckWindow = juce::Rectangle<float>::leftTopRightBottom (left, top, deckRight, bottom).toNearestInt();
    layout.counter = counterArea.toNearestInt();
    layout.reels = reelsArea.toNearestInt();
    layout.tableTitle = juce::Rectangle<float>::leftTopRightBottom (tableLeft, margin, right, margin + titleBand).toNearestInt();
    layout.tableWindow = juce::Rectangle<float>::leftTopRightBottom (tableLeft, top, right, bottom).toNearestInt();
    layout.divider = juce::roundToInt (divider);
    return layout;
}

//==============================================================================
// The tape deck's reels: the two rolls, the tape between them and over the head.
class MachinePanel::Reels final : public juce::Component
{
public:
    void setReadout (const machine::Readout& value)
    {
        readout = value;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        const auto width = area.getWidth();
        const auto height = area.getHeight();

        // The supply roll is the larger, and the takeup roll is 0.72 of it. The hub is the same for both.
        const auto radius = juce::jmin (width * 0.19f, height * 0.36f);
        const auto takeupRadius = radius * 0.72f;
        const auto hubRadius = radius * 0.36f;
        const juce::Point<float> supplyCentre (area.getX() + width * 0.27f, area.getY() + height * 0.44f);
        const juce::Point<float> takeupCentre (area.getX() + width * 0.73f, area.getY() + height * 0.44f);

        paintReel (g, supplyCentre, radius, hubRadius, readout.supplyAngle);
        paintReel (g, takeupCentre, takeupRadius, hubRadius, readout.takeupAngle);

        // The tape runs from the foot of the supply roll, over the two guides and the head, and up to the takeup roll.
        const juce::Point<float> headCentre (area.getCentreX(), area.getY() + height * 0.8f);
        const auto headWidth = width * 0.17f;
        const auto headHeight = height * 0.11f;
        const auto headTop = headCentre.y - headHeight * 0.5f;
        const auto guideHeight = headTop - headHeight * 0.12f;

        const juce::Point<float> departure (supplyCentre.x + radius * 0.5f, supplyCentre.y + radius * 0.866f);
        const juce::Point<float> arrival (takeupCentre.x - takeupRadius * 0.5f, takeupCentre.y + takeupRadius * 0.866f);
        const juce::Point<float> leftGuide (headCentre.x - headWidth * 0.62f, guideHeight);
        const juce::Point<float> rightGuide (headCentre.x + headWidth * 0.62f, guideHeight);

        juce::Path tape;
        tape.startNewSubPath (departure);
        tape.lineTo (leftGuide);
        tape.lineTo (rightGuide);
        tape.lineTo (arrival);

        g.setColour (tapeRun);
        g.strokePath (tape, juce::PathStrokeType (juce::jmax (2.0f, radius * 0.035f), juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

        // The head block, with its gap, and the two guide posts.
        g.setColour (palette::knobBody);
        g.fillRoundedRectangle (juce::Rectangle<float> (headWidth, headHeight).withCentre (headCentre), headHeight * 0.16f);

        g.setColour (lcdGlass);
        g.fillRect (juce::Rectangle<float> (headWidth * 0.5f, headHeight * 0.1f).withCentre (headCentre));

        g.setColour (metalLight);

        for (const auto& post : { leftGuide, rightGuide })
            g.fillEllipse (juce::Rectangle<float> (radius * 0.1f, radius * 0.1f).withCentre (post));
    }

private:
    machine::Readout readout;
};

//==============================================================================
// The tape counter: minutes and seconds in a small glass window. A click sets it to zero.
class MachinePanel::Counter final : public juce::Component, public juce::SettableTooltipClient
{
public:
    Counter()
    {
        setTooltip ("Click to set the counter to 0:00");
    }

    // Shows the time in whole seconds. The counter is painted only when the figure changes.
    void setSeconds (double seconds)
    {
        const auto whole = static_cast<int> (std::floor (std::max (0.0, seconds)));

        if (whole != shownSeconds)
        {
            shownSeconds = whole;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        const auto corner = area.getHeight() * 0.14f;

        g.setColour (lcdGlass);
        g.fillRoundedRectangle (area, corner);

        g.setColour (recessEdge);
        g.drawRoundedRectangle (area.reduced (0.5f), corner, 1.0f);

        const auto minutes = shownSeconds / 60;
        const auto remainder = shownSeconds % 60;
        const auto text = juce::String (minutes) + ":" + juce::String (remainder).paddedLeft ('0', 2);

        g.setColour (palette::vinylAccentColour);
        g.setFont (juce::Font (juce::FontOptions (area.getHeight() * 0.6f).withStyle ("Bold")));
        g.drawText (text, area, juce::Justification::centred, false);
    }

    void mouseDown (const juce::MouseEvent&) override
    {
        if (onReset)
            onReset();
    }

    std::function<void()> onReset;

private:
    int shownSeconds = 0;
};

//==============================================================================
// The turntable: the platter with its record, its label with the speed, the sheen and the mark that turn with it, and the tonearm.
class MachinePanel::Turntable final : public juce::Component
{
public:
    void setReadout (const machine::Readout& value)
    {
        readout = value;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        const auto radius = juce::jmin (area.getWidth() * 0.34f, area.getHeight() * 0.3f);
        const auto centre = area.getCentre();
        const auto platter = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);

        // The shadow under the platter, the rim, and the record with its light from the top left.
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillEllipse (platter.translated (radius * 0.03f, radius * 0.05f).expanded (radius * 0.03f));

        g.setColour (platterRim);
        g.fillEllipse (platter.expanded (radius * 0.035f));

        g.setGradientFill (juce::ColourGradient (platterLight, centre.x - radius * 0.4f, centre.y - radius * 0.5f,
                                                 platterDark, centre.x + radius, centre.y + radius, true));
        g.fillEllipse (platter);

        // The grooves are fixed, so that the turning does not show as a strobe.
        g.setColour (juce::Colours::white.withAlpha (0.035f));

        for (auto ring = radius * 0.4f; ring < radius * 0.95f; ring += radius * 0.018f)
            g.drawEllipse (juce::Rectangle<float> (ring * 2.0f, ring * 2.0f).withCentre (centre), 0.8f);

        // The sheen and the mark turn with the record.
        const auto turn = static_cast<float> (readout.platterAngle);

        juce::Path sheen;
        sheen.addPieSegment (platter.reduced (radius * 0.02f), turn - 0.45f, turn + 0.05f, 0.0f);

        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillPath (sheen);

        const juce::Point<float> markInner (centre.x + std::cos (turn) * radius * 0.42f, centre.y + std::sin (turn) * radius * 0.42f);
        const juce::Point<float> markOuter (centre.x + std::cos (turn) * radius * 0.92f, centre.y + std::sin (turn) * radius * 0.92f);

        g.setColour (metalLight.withAlpha (0.6f));
        g.drawLine (markInner.x, markInner.y, markOuter.x, markOuter.y, 2.0f);

        // The label is copper, with the speed printed on it. It does not turn, so the speed can be read from it.
        const auto label = juce::Rectangle<float> (radius * 0.68f, radius * 0.68f).withCentre (centre);

        g.setColour (palette::vinylAccentColour);
        g.fillEllipse (label);

        // The number and RPM sit above and below the spindle, which is at the centre, so that neither is crossed by it.
        g.setColour (labelInk);
        g.setFont (juce::Font (juce::FontOptions (radius * 0.2f).withStyle ("Bold")));
        g.drawText (juce::String (readout.rpm), label.translated (0.0f, -radius * 0.2f), juce::Justification::centred, false);

        g.setFont (juce::Font (juce::FontOptions (radius * 0.1f).withStyle ("Bold")));
        g.drawText ("RPM", label.translated (0.0f, radius * 0.18f), juce::Justification::centred, false);

        g.setColour (metalLight);
        g.fillEllipse (juce::Rectangle<float> (radius * 0.07f, radius * 0.07f).withCentre (centre));

        // The tonearm. Parked, it points up from its pivot, off the record; when it is down, it reaches the record's upper edge.
        const juce::Point<float> pivot (centre.x + radius * 1.22f, centre.y - radius * 0.62f);
        const juce::Point<float> playTip (centre.x + radius * 0.35f, centre.y - radius * 0.606f);
        const auto armLength = pivot.getDistanceFrom (playTip);
        const auto restAngle = -0.5 * machine::pi;
        const auto playAngle = std::atan2 (static_cast<double> (playTip.y - pivot.y), static_cast<double> (playTip.x - pivot.x));
        const auto armAngle = restAngle + machine::wrapPi (playAngle - restAngle) * readout.armPosition;
        const juce::Point<float> tip (pivot.x + armLength * static_cast<float> (std::cos (armAngle)),
                                      pivot.y + armLength * static_cast<float> (std::sin (armAngle)));

        juce::Path tube;
        tube.startNewSubPath (pivot);
        tube.lineTo (tip);

        g.setColour (armMetal);
        g.strokePath (tube, juce::PathStrokeType (radius * 0.03f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path shell;
        shell.addRectangle (juce::Rectangle<float> (-radius * 0.05f, -radius * 0.03f, radius * 0.1f, radius * 0.06f));
        shell.applyTransform (juce::AffineTransform::rotation (static_cast<float> (armAngle)).translated (tip.x, tip.y));

        g.setColour (metalLight);
        g.fillPath (shell);

        // The counterweight behind the pivot, and the pivot.
        const auto counterweight = pivot - (tip - pivot) * 0.22f;

        g.setColour (platterDark);
        g.fillEllipse (juce::Rectangle<float> (radius * 0.12f, radius * 0.12f).withCentre (counterweight));

        g.setColour (palette::knobShadow);
        g.fillEllipse (juce::Rectangle<float> (radius * 0.12f, radius * 0.12f).withCentre (pivot));

        g.setColour (palette::knobBody);
        g.fillEllipse (juce::Rectangle<float> (radius * 0.07f, radius * 0.07f).withCentre (pivot));
    }

private:
    machine::Readout readout;
};

//==============================================================================
MachinePanel::MachinePanel (juce::AudioProcessorValueTreeState& apvts, std::function<double()> hostTempoBpm)
    : hostTempo (std::move (hostTempoBpm)),
      spinDown (apvts.getRawParameterValue (hordak::params::id::vinylSpinDown)),
      spinLength (apvts.getRawParameterValue (hordak::params::id::vinylSpinLength)),
      rpmChoice (apvts.getRawParameterValue (hordak::params::id::vinylRPM)),
      tapeStopOn (apvts.getRawParameterValue (hordak::params::id::tapeStopOn)),
      tapeStopLength (apvts.getRawParameterValue (hordak::params::id::tapeStopLength)),
      lastTick (juce::Time::getMillisecondCounterHiRes() * 0.001),
      reels (std::make_unique<Reels>()),
      counter (std::make_unique<Counter>()),
      turntable (std::make_unique<Turntable>())
{
    addAndMakeVisible (*reels);
    addAndMakeVisible (*counter);
    addAndMakeVisible (*turntable);

    counter->onReset = [this] { motion.resetCounter(); };

    startTimerHz (tickRateHz);
}

MachinePanel::~MachinePanel() = default;

void MachinePanel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();
    rack::paintFaceplate (g, bounds.toFloat(), cardFor (Page::vinyl), faceplateTexture, machine::unitsHeld);

    const auto layout = machine::layoutFor (bounds);
    paintRecess (g, layout.deckWindow.toFloat());
    paintRecess (g, layout.tableWindow.toFloat());

    // The groove between the two sections: a dark line, with a light one beside it.
    const auto windowTop = static_cast<float> (layout.deckWindow.getY());
    const auto windowBottom = static_cast<float> (layout.deckWindow.getBottom());

    g.setColour (palette::divider.darker (0.6f));
    g.drawVerticalLine (layout.divider - 1, windowTop, windowBottom);

    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawVerticalLine (layout.divider, windowTop, windowBottom);

    // The titles, in the style of the module titles: cream, bold and uppercase.
    const auto titleHeight = static_cast<float> (bounds.getHeight()) / static_cast<float> (machine::unitsHeld) * 0.17f;

    g.setColour (palette::cream);
    g.setFont (juce::Font (juce::FontOptions (titleHeight).withStyle ("Bold")));
    g.drawFittedText ("TAPE DECK", layout.deckTitle, juce::Justification::centred, 1);
    g.drawFittedText ("TURNTABLE", layout.tableTitle, juce::Justification::centred, 1);
}

void MachinePanel::resized()
{
    // The brushed metal is made for this size once, here, rather than on every paint.
    faceplateTexture = rack::makeBrushedTexture (getWidth(), getHeight());

    const auto layout = machine::layoutFor (getLocalBounds());
    counter->setBounds (layout.counter);
    reels->setBounds (layout.reels);
    turntable->setBounds (layout.tableWindow);
}

void MachinePanel::timerCallback()
{
    // The time since the last tick, kept short, so that a pause (the window moved, the machine was asleep) does not jump the parts.
    // The machine keeps its time while its page is hidden, as the tape does: a hidden component costs nothing to repaint.
    const auto now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const auto step = juce::jlimit (0.0, longestStep, now - lastTick);
    lastTick = now;

    const auto rpmIndex = juce::jlimit (0, static_cast<int> (hordak::dsp::vinylRpmChoices.size()) - 1,
                                        juce::roundToInt (rpmChoice->load (std::memory_order_relaxed)));

    machine::Inputs inputs;
    inputs.spinDown = spinDown->load (std::memory_order_relaxed) >= hordak::dsp::vinylSpinTrigger;
    inputs.spinLengthIndex = juce::jlimit (0, hordak::dsp::tapeStopLengthCount - 1,
                                           juce::roundToInt (spinLength->load (std::memory_order_relaxed)));
    inputs.rpm = hordak::dsp::vinylRpmChoices[static_cast<size_t> (rpmIndex)];
    inputs.tapeStop = tapeStopOn->load (std::memory_order_relaxed) >= 0.5f;
    inputs.tapeStopLength = juce::jlimit (0, hordak::dsp::tapeStopLengthCount - 1,
                                          juce::roundToInt (tapeStopLength->load (std::memory_order_relaxed)));
    inputs.hostTempoBpm = hostTempo ? hostTempo() : 0.0;

    if (! motion.update (inputs, step))
        return;

    const auto readout = motion.readout();
    reels->setReadout (readout);
    turntable->setReadout (readout);
    counter->setSeconds (readout.counterSeconds);
}

} // namespace hordak::ui
