#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

namespace Palette
{
    // Faithful Reason Malström industrial sage-green & olive metallic hardware palette
    inline const juce::Colour rackChassis     { 0xff1d221c };
    inline const juce::Colour rackEar         { 0xff323b30 };
    inline const juce::Colour headerGreenTop  { 0xff52753f };
    inline const juce::Colour headerGreenBot  { 0xff3a572c };
    inline const juce::Colour faceplateTop    { 0xffc8d1bc };
    inline const juce::Colour faceplateBottom { 0xffaeb9a0 };
    inline const juce::Colour stripGreen      { 0xff425834 };
    inline const juce::Colour stripGreenDark  { 0xff2f4224 };
    inline const juce::Colour panelDark       { 0xff2c3a25 };
    inline const juce::Colour panelMid        { 0xffbcc6b0 };
    inline const juce::Colour panelInset      { 0xffaeb8a0 };
    inline const juce::Colour borderDark      { 0xff4c5942 };
    inline const juce::Colour borderLight     { 0xffe4eadb };

    inline const juce::Colour lcdBg           { 0xff13220f };
    inline const juce::Colour lcdGrid         { 0xff26401d };
    inline const juce::Colour lcdGreen        { 0xffb8f248 };
    inline const juce::Colour lcdGreenDim     { 0xff588224 };
    inline const juce::Colour amberBright     { 0xfff5bd2a };
    inline const juce::Colour amberGlow       { 0xffe29012 };
    inline const juce::Colour amberDim        { 0xff4d4228 };
    inline const juce::Colour ledRed          { 0xffff4526 };
    inline const juce::Colour ledGreen        { 0xff8ae638 };

    inline const juce::Colour silverBtnTop    { 0xffe2e6da };
    inline const juce::Colour silverBtnBot    { 0xffb8c0ae };

    // Iconic 4 hardware dial colors of Malström
    inline const juce::Colour knobCream       { 0xffe0e2d6 };
    inline const juce::Colour knobYellow      { 0xffdad036 };
    inline const juce::Colour knobLime        { 0xffcad836 };
    inline const juce::Colour knobTeal        { 0xff68a2b8 };

    inline const juce::Colour labelDark       { 0xff1b2416 };
    inline const juce::Colour labelLight      { 0xfff0f4e8 };
    inline const juce::Colour labelMuted      { 0xff46523e };
    inline const juce::Colour knobBody        { 0xff2b302a };
    inline const juce::Colour knobRing        { 0xff7b8472 };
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
