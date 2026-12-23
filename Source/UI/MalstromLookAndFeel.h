#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

namespace Palette
{
    inline const juce::Colour rackChassis     { 0xff1f2328 };
    inline const juce::Colour faceplateTop    { 0xff6e7780 };
    inline const juce::Colour faceplateBottom { 0xff545c64 };
    inline const juce::Colour panelDark       { 0xff2b3036 };
    inline const juce::Colour panelMid        { 0xff464d54 };
    inline const juce::Colour panelInset      { 0xff363c42 };
    inline const juce::Colour borderDark      { 0xff181b1f };
    inline const juce::Colour borderLight     { 0xff8b949e };

    inline const juce::Colour lcdBg           { 0xff171109 };
    inline const juce::Colour lcdGrid         { 0xff382714 };
    inline const juce::Colour amberBright     { 0xffffb038 };
    inline const juce::Colour amberGlow       { 0xffff841a };
    inline const juce::Colour amberDim        { 0xff5a3a18 };
    inline const juce::Colour ledRed          { 0xffff422e };
    inline const juce::Colour ledGreen        { 0xff5ce66a };

    inline const juce::Colour labelLight      { 0xffeef2f6 };
    inline const juce::Colour labelMuted      { 0xffb8c0c8 };
    inline const juce::Colour knobBody        { 0xff262a2f };
    inline const juce::Colour knobRing        { 0xff9aa3ad };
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
};

} // namespace graintable::ui
