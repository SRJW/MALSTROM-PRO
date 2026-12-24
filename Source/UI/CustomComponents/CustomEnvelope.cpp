#include "UI/CustomComponents/CustomEnvelope.h"

namespace graintable::ui
{

CustomEnvelope::CustomEnvelope(juce::AudioProcessorValueTreeState& apvts,
                               const char* atkParamId,
                               const char* decParamId,
                               const char* susParamId,
                               const char* relParamId,
                               const juce::String& sectionName)
    : atk_(CustomSlider::Style::VerticalFader, "A", sectionName + " Attack", true),
      dec_(CustomSlider::Style::VerticalFader, "D", sectionName + " Decay", true),
      sus_(CustomSlider::Style::VerticalFader, "S", sectionName + " Sustain", true),
      rel_(CustomSlider::Style::VerticalFader, "R", sectionName + " Release", true)
{
    atk_.bindToParam(apvts, atkParamId);
    dec_.bindToParam(apvts, decParamId);
    sus_.bindToParam(apvts, susParamId);
    rel_.bindToParam(apvts, relParamId);

    for (auto* s : { &atk_, &dec_, &sus_, &rel_ })
        addAndMakeVisible(*s);
}

void CustomEnvelope::paint(juce::Graphics& g)
{
    CustomPanel::drawRecessedGreenWell(g, getLocalBounds(), 0x4482u);
}

void CustomEnvelope::resized()
{
    auto inner = getLocalBounds().reduced(4, 4);
    const int fw = inner.getWidth() / 4;
    atk_.setBounds(inner.removeFromLeft(fw));
    dec_.setBounds(inner.removeFromLeft(fw));
    sus_.setBounds(inner.removeFromLeft(fw));
    rel_.setBounds(inner);
}

} // namespace graintable::ui
