#include "UI/CustomComponents/CustomKnob.h"

#include <algorithm>
#include <cmath>

namespace graintable::ui
{

CustomKnob::CustomKnob(juce::AudioProcessorValueTreeState& apvts,
                       const char* paramId,
                       const juce::String& labelText,
                       const juce::String& tooltipText,
                       bool bipolar,
                       KnobColor color,
                       float dialDiameterPx)
    : labelText_(labelText),
      bipolar_(bipolar),
      color_(color),
      dialDiameterPx_(dialDiameterPx)
{
    slider_.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider_.setPopupDisplayEnabled(true, true, nullptr);
    slider_.setWantsKeyboardFocus(false);
    slider_.setTooltip(tooltipText);
    slider_.setAlpha(0.0f); // CustomKnob::paint renders exact pixel geometry cleanly
    slider_.onValueChange = [this]() { repaint(); };
    addAndMakeVisible(slider_);

    attachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider_);
}

void CustomKnob::resized()
{
    slider_.setBounds(getLocalBounds());
}

void CustomKnob::paint(juce::Graphics& g)
{
    const auto dialBounds = getLocalBounds().withTrimmedBottom(13).toFloat();
    const auto centre = dialBounds.getCentre();
    const float maxR = std::min(dialBounds.getWidth(), dialBounds.getHeight()) * 0.42f;
    const float radius = std::min(maxR, dialDiameterPx_ * 0.5f);

    const float startAngle = juce::MathConstants<float>::pi * 1.25f;
    const float endAngle = juce::MathConstants<float>::pi * 2.75f;
    const float norm = static_cast<float>(slider_.valueToProportionOfLength(slider_.getValue()));
    const float angle = startAngle + norm * (endAngle - startAngle);

    juce::Colour capCol = Palette::knobCream;
    if (color_ == KnobColor::Yellow)    capCol = Palette::knobYellow;
    else if (color_ == KnobColor::Lime) capCol = Palette::knobLime;
    else if (color_ == KnobColor::Teal) capCol = Palette::knobTeal;
    else if (color_ == KnobColor::Dark) capCol = Palette::knobDark;

    // Pale silkscreened scale arc + 11 crisp Malström hardware dots
    const float rDot = radius + 3.0f;
    {
        juce::Path scaleArc;
        scaleArc.addCentredArc(centre.x, centre.y, rDot, rDot, 0.0f, startAngle, endAngle, true);
        g.setColour(Palette::borderLight.withAlpha(0.58f));
        g.strokePath(scaleArc, juce::PathStrokeType(1.1f));
    }

    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float tickAngle = startAngle + t * (endAngle - startAngle);
        const bool isCenter = (i == numTicks / 2);
        const float dx = centre.x + rDot * std::sin(tickAngle);
        const float dy = centre.y - rDot * std::cos(tickAngle);
        const float dotSz = (isCenter && bipolar_) ? 2.4f : 1.7f;

        g.setColour((isCenter && bipolar_) ? Palette::amberGlow.darker(0.15f) : Palette::labelDark.withAlpha(0.92f));
        g.fillEllipse(dx - dotSz * 0.5f, dy - dotSz * 0.5f, dotSz, dotSz);
    }

    // Cast hardware shadow downward-right
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillEllipse(centre.x - radius + 1.5f, centre.y - radius + 2.0f, radius * 2.0f, radius * 2.0f);

    // Machined dark skirt
    const auto knobArea = juce::Rectangle<float>(centre.x - radius, centre.y - radius,
                                                 radius * 2.0f, radius * 2.0f);
    juce::ColourGradient skirtGrad(Palette::knobBody.brighter(0.28f), centre.x - radius * 0.4f, centre.y - radius * 0.7f,
                                   Palette::knobBody.darker(0.45f), centre.x + radius * 0.5f, centre.y + radius * 0.8f, false);
    g.setGradientFill(skirtGrad);
    g.fillEllipse(knobArea);
    g.setColour(Palette::labelDark);
    g.drawEllipse(knobArea, 1.0f);

    g.setColour(Palette::borderLight.withAlpha(0.22f));
    g.drawEllipse(knobArea.reduced(1.0f), 0.7f);

    // Colored top cap
    const float topR = radius * 0.77f;
    const auto topArea = juce::Rectangle<float>(centre.x - topR, centre.y - topR, topR * 2.0f, topR * 2.0f);
    juce::ColourGradient capGrad(capCol.brighter(0.22f), centre.x - topR * 0.35f, centre.y - topR * 0.85f,
                                 capCol.darker(0.22f), centre.x + topR * 0.35f, centre.y + topR * 0.85f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(topArea);
    g.setColour(capCol.darker(0.55f));
    g.drawEllipse(topArea, 0.9f);

    // Crisp pointer line
    const float px1 = centre.x + radius * 0.14f * std::sin(angle);
    const float py1 = centre.y - radius * 0.14f * std::cos(angle);
    const float px2 = centre.x + radius * 0.82f * std::sin(angle);
    const float py2 = centre.y - radius * 0.82f * std::cos(angle);
    g.setColour(color_ == KnobColor::Dark ? Palette::knobCream : Palette::labelDark);
    g.drawLine(px1, py1, px2, py2, 2.0f);

    // Bottom silkscreened label
    g.setColour(Palette::labelDark);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawFittedText(labelText_, getLocalBounds().removeFromBottom(13), juce::Justification::centred, 1, 0.8f);
}

} // namespace graintable::ui
