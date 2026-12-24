#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

namespace Palette
{
    // Faithful classic Malström hardware palette (olive-sage brushed metal + cool leaf-green wells)
    inline const juce::Colour rackChassis     { 0xff182116 };
    inline const juce::Colour rackEar         { 0xff3d5c37 };
    inline const juce::Colour rackEarDark     { 0xff2b4326 };
    inline const juce::Colour headerGreenTop  { 0xff59844e };
    inline const juce::Colour headerGreenBot  { 0xff4a7241 };
    inline const juce::Colour faceplateTop    { 0xffbacab6 };
    inline const juce::Colour faceplateBottom { 0xffa4b4a0 };
    inline const juce::Colour wellGreenTop    { 0xff5c8b51 };
    inline const juce::Colour wellGreenBot    { 0xff47703e };
    inline const juce::Colour stripGreen      { 0xff2e4429 };
    inline const juce::Colour stripGreenDark  { 0xff21331d };
    inline const juce::Colour panelDark       { 0xff283b22 };
    inline const juce::Colour panelMid        { 0xffb3c3af };
    inline const juce::Colour panelInset      { 0xff808e7c };
    inline const juce::Colour outputPlateTop  { 0xff82907e };
    inline const juce::Colour outputPlateBot  { 0xff6e7b6b };
    inline const juce::Colour tapeCream       { 0xffeae5d0 };
    inline const juce::Colour borderDark      { 0xff42543d };
    inline const juce::Colour borderLight     { 0xffe4eee1 };

    inline const juce::Colour lcdBg           { 0xff111c0d };
    inline const juce::Colour lcdGrid         { 0xff233a1a };
    inline const juce::Colour lcdGreen        { 0xff9de332 };
    inline const juce::Colour lcdGreenDim     { 0xff4d7a1d };
    inline const juce::Colour amberBright     { 0xfff4be2a };
    inline const juce::Colour amberGlow       { 0xffe29012 };
    inline const juce::Colour amberDim        { 0xff4a4126 };
    inline const juce::Colour ledRed          { 0xffff4526 };
    inline const juce::Colour ledGreen        { 0xff8ae638 };

    inline const juce::Colour silverBtnTop    { 0xffdbe0d4 };
    inline const juce::Colour silverBtnBot    { 0xffacb5a2 };

    // Hardware rotary knob color palette (Cream, Yellow, Lime, Teal-Blue, Dark Charcoal)
    inline const juce::Colour knobCream       { 0xffe4e6dc };
    inline const juce::Colour knobYellow      { 0xffe2d32e };
    inline const juce::Colour knobLime        { 0xffc6d432 };
    inline const juce::Colour knobTeal        { 0xff529ab8 };
    inline const juce::Colour knobDark        { 0xff383e36 };

    inline const juce::Colour labelDark       { 0xff192214 };
    inline const juce::Colour labelLight      { 0xfff1f5ea };
    inline const juce::Colour labelMuted      { 0xff46543d };
    inline const juce::Colour knobBody        { 0xff272d25 };
    inline const juce::Colour knobRing        { 0xff7b8572 };
} // namespace Palette

// Shared procedural brushed metallic texture & 3D hardware bevel helpers
void fillTexturedPlate(juce::Graphics& g,
                       juce::Rectangle<float> area,
                       juce::Colour topCol,
                       juce::Colour botCol,
                       float noiseStrength = 0.035f,
                       std::uint32_t seed = 0x51a7e1u);

void drawBevelGroove(juce::Graphics& g, juce::Rectangle<float> r, bool recessed = false);

void drawDiagonalFilterPod(juce::Graphics& g,
                           juce::Point<float> resCentre, float resRadius,
                           juce::Point<float> freqCentre, float freqRadius);

void drawGothicMalstromLogo(juce::Graphics& g, juce::Rectangle<float> bounds);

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
