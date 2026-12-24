#pragma once

#include "UI/MalstromLookAndFeel.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace graintable::ui
{

enum class KnobColor
{
    Cream = 0,
    Yellow = 1,
    Lime = 2,
    Teal = 3,
    Dark = 4
};

class CustomKnob final : public juce::Component
{
public:
    CustomKnob(juce::AudioProcessorValueTreeState& apvts,
               const char* paramId,
               const juce::String& labelText,
               const juce::String& tooltipText,
               bool bipolar = false,
               KnobColor color = KnobColor::Cream,
               float dialDiameterPx = 30.0f);

    void paint(juce::Graphics& g) override;
    void resized() override;

    [[nodiscard]] juce::Slider& getSlider() noexcept { return slider_; }
    [[nodiscard]] float getDialRadius() const noexcept { return dialDiameterPx_ * 0.5f; }

private:
    juce::Slider slider_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment_;
    juce::String labelText_;
    bool bipolar_ = false;
    KnobColor color_ = KnobColor::Cream;
    float dialDiameterPx_ = 30.0f;
};

} // namespace graintable::ui
