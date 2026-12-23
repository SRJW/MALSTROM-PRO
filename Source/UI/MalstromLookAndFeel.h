#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

namespace Palette
{
    // Malström-inspired brushed steel-slate & dark charcoal hardware palette
    inline const juce::Colour rackChassis     { 0xff1b1f24 };
    inline const juce::Colour rackEar         { 0xff3b424c };
    inline const juce::Colour faceplateTop    { 0xff7b8591 };
    inline const juce::Colour faceplateBottom { 0xff5a636e };
    inline const juce::Colour panelDark       { 0xff252b33 };
    inline const juce::Colour panelMid        { 0xff39404a };
    inline const juce::Colour panelInset      { 0xff2d333c };
    inline const juce::Colour borderDark      { 0xff15181c };
    inline const juce::Colour borderLight     { 0xff9aa4b0 };

    inline const juce::Colour lcdBg           { 0xff181006 };
    inline const juce::Colour lcdGrid         { 0xff3b260f };
    inline const juce::Colour amberBright     { 0xffffb236 };
    inline const juce::Colour amberGlow       { 0xffff7e14 };
    inline const juce::Colour amberDim        { 0xff5c3914 };
    inline const juce::Colour ledRed          { 0xffff3e24 };
    inline const juce::Colour ledGreen        { 0xff52e060 };

    inline const juce::Colour labelLight      { 0xfff0f4f8 };
    inline const juce::Colour labelMuted      { 0xffc0c8d0 };
    inline const juce::Colour knobBody        { 0xff22262c };
    inline const juce::Colour knobRing        { 0xffaeb7c2 };
} // namespace Palette

class MalstromLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    MalstromLookAndFeel();

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPos,
                          float minSliderPos,
                          float maxSliderPos,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    void drawToggleButton(juce::Graphics& g,
                          juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;
};

} // namespace graintable::ui
