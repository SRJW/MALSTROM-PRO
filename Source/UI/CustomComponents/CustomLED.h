#pragma once

#include "UI/MalstromLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

class CustomLED final : public juce::Component
{
public:
    enum class Style
    {
        RoundIndicator, // "note on" circular amber LED + label
        StereoMeter     // 12-segment vertical L/R peak bar meter
    };

    CustomLED(Style style, const juce::String& labelText = "");

    void setGlow(float intensity) noexcept;
    void setStereoLevels(float left, float right) noexcept;
    void paint(juce::Graphics& g) override;

private:
    Style style_;
    juce::String labelText_;
    float glow_ = 0.0f;
    float peakLeft_ = 0.0f;
    float peakRight_ = 0.0f;
};

} // namespace graintable::ui
