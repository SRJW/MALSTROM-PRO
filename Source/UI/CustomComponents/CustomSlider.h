#pragma once

#include "UI/MalstromLookAndFeel.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace graintable::ui
{

class CustomSlider final : public juce::Component,
                           public juce::SettableTooltipClient
{
public:
    enum class Style
    {
        VerticalFader,
        HorizontalIndex,
        PitchBendWheel,
        ModWheel
    };

    CustomSlider(Style style,
                 const juce::String& labelText = "",
                 const juce::String& tooltipText = "",
                 bool inGreenWell = false);

    void bindToParam(juce::AudioProcessorValueTreeState& apvts, const char* paramId);
    void setWheelCallback(std::function<void(float)> onChange);
    void setExternalWheelValue(float value) noexcept;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void updateWheelFromY(float y);

    Style style_;
    juce::String labelText_;
    bool inGreenWell_ = false;
    juce::Slider slider_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment_;
    std::function<void(float)> onWheelChange_;
    float wheelValue_ = 0.0f;
    bool wheelDragging_ = false;
};

} // namespace graintable::ui
