#include "ModuleCard.h"

#include "HordakLookAndFeel.h"
#include "RackFaceplate.h"

namespace hordak::ui
{

//==============================================================================
// The ON switch of a module: a lit dot at the top of the name column.
class ModuleCard::LedButton final : public juce::Button
{
public:
    LedButton() : juce::Button ("ON")
    {
        setClickingTogglesState (true);
    }

    void paintButton (juce::Graphics& g, bool, bool) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced (static_cast<float> (getWidth()) * 0.14f);

        if (getToggleState())
        {
            g.setColour (palette::ledOn.withAlpha (0.28f));
            g.fillEllipse (bounds.expanded (bounds.getWidth() * 0.45f));
        }

        g.setColour (getToggleState() ? palette::ledOn : palette::ledOff);
        g.fillEllipse (bounds);
    }
};

//==============================================================================
namespace
{

// The parts of a unit, from its size: the ears, the name column at the left, the rule between the name and the controls, and
// the controls row at the right. Painting and layout both use these, so they agree.
struct UnitLayout
{
    float ruleX = 0.0f;
    juce::Rectangle<float> name;
    juce::Rectangle<float> controls;
};

UnitLayout unitLayoutFor (float width, float height)
{
    const auto ear = rack::earWidthFor (width);
    const auto gap = width * 0.008f;
    const auto ruleX = ear + width * 0.095f;
    const auto top = height * 0.09f;
    const auto bottom = height * 0.91f;

    UnitLayout layout;
    layout.ruleX = ruleX;
    layout.name = juce::Rectangle<float>::leftTopRightBottom (ear + gap, top, ruleX - gap, bottom);
    layout.controls = juce::Rectangle<float>::leftTopRightBottom (ruleX + gap, top, width - ear - gap, bottom);
    return layout;
}

} // namespace

//==============================================================================
ModuleCard::ModuleCard (juce::AudioProcessorValueTreeState& apvts, const PanelSpec& spec, Page pageToShow, MidiLearnTarget& midi)
    : title (spec.title),
      page (pageToShow)
{
    for (const auto& controlSpec : spec.controls)
    {
        auto control = std::make_unique<Control>();
        control->spec = controlSpec;

        const juce::String parameterId (controlSpec.parameterId);

        switch (controlSpec.kind)
        {
            case ControlKind::knob:
                control->knob = std::make_unique<CustomKnob> (apvts, controlSpec, pageToShow, midi);
                addAndMakeVisible (*control->knob);
                break;

            case ControlKind::combo:
            {
                control->combo = std::make_unique<juce::ComboBox> (parameterId);

                if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (parameterId)))
                    control->combo->addItemList (choice->choices, 1);

                control->caption = std::make_unique<juce::Label> (parameterId, controlSpec.label);
                control->caption->setFont (juce::Font (juce::FontOptions (11.0f)));
                control->caption->setColour (juce::Label::textColourId, palette::muted);
                control->caption->setJustificationType (juce::Justification::centred);
                control->caption->setMinimumHorizontalScale (0.7f);

                addAndMakeVisible (*control->caption);
                addAndMakeVisible (*control->combo);
                control->comboAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, parameterId, *control->combo);
                break;
            }

            case ControlKind::toggle:
            {
                control->button = std::make_unique<juce::TextButton> (controlSpec.label);
                control->button->setClickingTogglesState (true);
                control->button->setColour (juce::TextButton::buttonOnColourId, accentFor (pageToShow));

                addAndMakeVisible (*control->button);
                control->buttonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, parameterId, *control->button);
                break;
            }

            case ControlKind::trigger:
            {
                // A switch that stops the turntable when it is on and starts it again when it is off. The
                // parameter is 1 while the switch is on, 0 when it is off.
                control->button = std::make_unique<juce::TextButton> (controlSpec.label);
                control->button->setClickingTogglesState (true);
                control->button->setColour (juce::TextButton::buttonOnColourId, accentFor (pageToShow));
                addAndMakeVisible (*control->button);

                if (auto* parameter = apvts.getParameter (parameterId))
                {
                    auto* button = control->button.get();
                    control->triggerAttachment = std::make_unique<juce::ParameterAttachment> (*parameter,
                                                                                              [button] (float value)
                                                                                              {
                                                                                                  button->setToggleState (value > 0.5f, juce::dontSendNotification);
                                                                                              });
                    auto* attachment = control->triggerAttachment.get();
                    button->onClick = [button, attachment]
                    {
                        attachment->setValueAsCompleteGesture (button->getToggleState() ? 1.0f : 0.0f);
                    };
                    attachment->sendInitialUpdate();
                }
                break;
            }
        }

        controls.push_back (std::move (control));
    }

    if (spec.ledParameterId != nullptr)
    {
        led = std::make_unique<LedButton>();
        addAndMakeVisible (*led);
        ledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, juce::String (spec.ledParameterId), *led);
    }
}

ModuleCard::~ModuleCard() = default;

void ModuleCard::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    rack::paintFaceplate (g, bounds, cardFor (page), faceplateTexture);

    const auto layout = unitLayoutFor (bounds.getWidth(), bounds.getHeight());

    // The rule between the name and the controls.
    g.setColour (palette::divider);
    g.drawLine (layout.ruleX, layout.name.getY(), layout.ruleX, layout.name.getBottom(), 1.0f);

    if (title.isNotEmpty())
    {
        // Under the ON switch when the module has one, otherwise in the middle of the name column.
        const auto top = led != nullptr ? bounds.getHeight() * 0.3f : layout.name.getY();
        const auto nameArea = juce::Rectangle<float>::leftTopRightBottom (layout.name.getX(), top, layout.name.getRight(), layout.name.getBottom());

        g.setColour (palette::cream);
        g.setFont (juce::Font (juce::FontOptions (bounds.getHeight() * 0.115f).withStyle ("Bold")));
        g.drawFittedText (title.toUpperCase(), nameArea.toNearestInt(), juce::Justification::centred, 2);
    }
}

void ModuleCard::resized()
{
    const auto bounds = getLocalBounds().toFloat();

    // The brushed metal is made for this size once, here, rather than on every paint.
    faceplateTexture = rack::makeBrushedTexture (getWidth(), getHeight());

    const auto layout = unitLayoutFor (bounds.getWidth(), bounds.getHeight());

    if (led != nullptr)
    {
        const auto ledSize = bounds.getHeight() * 0.13f;
        const auto centre = juce::Point<float> (layout.name.getCentreX(), bounds.getHeight() * 0.19f);
        led->setBounds (juce::Rectangle<float> (ledSize, ledSize).withCentre (centre).toNearestInt());
    }

    layoutControls (layout.controls.toNearestInt());
}

void ModuleCard::layoutControls (juce::Rectangle<int> area)
{
    // Each control takes its share of the row, by its weight, so the row is divided by the total of the shares.
    float totalShares = 0.0f;

    for (const auto& control : controls)
        totalShares += static_cast<float> (juce::jmax (1, control->spec.weight));

    if (totalShares <= 0.0f)
        return;

    // Each cell's edges are rounded from their exact positions, so that neighbouring cells meet with no gap and no overlap.
    auto exactLeft = static_cast<float> (area.getX());

    for (const auto& control : controls)
    {
        const auto share = static_cast<float> (juce::jmax (1, control->spec.weight)) / totalShares;
        const auto left = juce::roundToInt (exactLeft);

        exactLeft += static_cast<float> (area.getWidth()) * share;

        const auto right = juce::roundToInt (exactLeft);
        placeControl (*control, juce::Rectangle<int> (left, area.getY(), right - left, area.getHeight()));
    }
}

void ModuleCard::placeControl (Control& control, juce::Rectangle<int> cell)
{
    const auto area = cell.toFloat();

    switch (control.spec.kind)
    {
        case ControlKind::knob:
            // The knob draws its own label above the dial and its value below, within its cell.
            control.knob->setBounds (cell);
            break;

        case ControlKind::combo:
        {
            // The label sits above the box, and the two are centred in the cell.
            const auto labelHeight = juce::jmin (area.getHeight() * 0.17f, 14.0f);
            const auto boxHeight = juce::jmin (area.getHeight() * 0.3f, 26.0f);
            const auto gap = 4.0f;
            const auto top = area.getCentreY() - (labelHeight + gap + boxHeight) * 0.5f;
            const auto boxWidth = juce::jmin (area.getWidth() * 0.92f, 170.0f);
            const auto boxCentre = juce::Point<float> (area.getCentreX(), top + labelHeight + gap + boxHeight * 0.5f);

            control.caption->setBounds (juce::Rectangle<float> (area.getX(), top, area.getWidth(), labelHeight).toNearestInt());
            control.combo->setBounds (juce::Rectangle<float> (boxWidth, boxHeight).withCentre (boxCentre).toNearestInt());
            break;
        }

        case ControlKind::toggle:
        case ControlKind::trigger:
        {
            const auto height = juce::jmin (area.getHeight() * 0.3f, 26.0f);
            const auto width = juce::jmin (area.getWidth() * 0.92f, 170.0f);
            control.button->setBounds (juce::Rectangle<float> (width, height).withCentre (area.getCentre()).toNearestInt());
            break;
        }
    }
}

void ModuleCard::forEachKnob (const std::function<void (CustomKnob&)>& visit)
{
    for (auto& control : controls)
        if (control->knob != nullptr)
            visit (*control->knob);
}

} // namespace hordak::ui
