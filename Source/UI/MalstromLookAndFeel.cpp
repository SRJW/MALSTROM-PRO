#include "UI/MalstromLookAndFeel.h"

#include <cmath>

namespace graintable::ui
{

MalstromLookAndFeel::MalstromLookAndFeel()
{
    setColour(juce::TooltipWindow::backgroundColourId, Palette::lcdBg);
    setColour(juce::TooltipWindow::textColourId, Palette::amberBright);
    setColour(juce::TooltipWindow::outlineColourId, Palette::amberGlow);
    setColour(juce::PopupMenu::backgroundColourId, Palette::panelDark);
    setColour(juce::PopupMenu::textColourId, Palette::labelLight);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::amberGlow);
    setColour(juce::PopupMenu::highlightedTextColourId, Palette::lcdBg);
}

void MalstromLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPos,
                                           float rotaryStartAngle,
                                           float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height)).reduced(2.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.44f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool isBipolar = slider.getProperties().getWithDefault("bipolar", false);

    // Tick marks around perimeter
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const bool isCenter = (i == numTicks / 2);
        const float rInner = radius + 2.0f;
        const float rOuter = radius + (isCenter && isBipolar ? 5.5f : 4.2f);
        const float x1 = centre.x + rInner * std::sin(tickAngle);
        const float y1 = centre.y - rInner * std::cos(tickAngle);
        const float x2 = centre.x + rOuter * std::sin(tickAngle);
        const float y2 = centre.y - rOuter * std::cos(tickAngle);

        g.setColour((isCenter && isBipolar) ? Palette::amberBright : Palette::labelMuted.withAlpha(0.75f));
        g.drawLine(x1, y1, x2, y2, (isCenter && isBipolar) ? 1.5f : 1.0f);
    }

    // Active arc highlight
    if (radius > 8.0f)
    {
        juce::Path arcPath;
        const float arcRadius = radius + 1.2f;
        if (isBipolar)
        {
            const float centerAngle = 0.5f * (rotaryStartAngle + rotaryEndAngle);
            arcPath.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                  std::min(centerAngle, angle), std::max(centerAngle, angle), true);
        }
        else
        {
            arcPath.addCentredArc(centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                                  rotaryStartAngle, angle, true);
        }
        g.setColour(Palette::amberGlow.withAlpha(0.85f));
        g.strokePath(arcPath, juce::PathStrokeType(1.8f));
    }

    // Drop shadow
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillEllipse(centre.x - radius + 1.0f, centre.y - radius + 2.0f, radius * 2.0f, radius * 2.0f);

    // Metallic rim + dark knob cap
    const auto knobArea = juce::Rectangle<float>(centre.x - radius, centre.y - radius,
                                                 radius * 2.0f, radius * 2.0f);
    juce::ColourGradient bodyGrad(Palette::knobBody.brighter(0.22f), centre.x, centre.y - radius,
                                  Palette::knobBody.darker(0.35f), centre.x, centre.y + radius, false);
    g.setGradientFill(bodyGrad);
    g.fillEllipse(knobArea);

    g.setColour(Palette::knobRing.withAlpha(0.7f));
    g.drawEllipse(knobArea, 1.3f);

    // Inner bevel cap
    const float innerR = radius * 0.72f;
    g.setColour(Palette::knobBody.darker(0.15f));
    g.fillEllipse(centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

    // Pointer indicator line
    const float px1 = centre.x + radius * 0.25f * std::sin(angle);
    const float py1 = centre.y - radius * 0.25f * std::cos(angle);
    const float px2 = centre.x + radius * 0.90f * std::sin(angle);
    const float py2 = centre.y - radius * 0.90f * std::cos(angle);

    g.setColour(Palette::amberBright);
    g.drawLine(px1, py1, px2, py2, 2.2f);
}

void MalstromLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPos,
                                           float /*minSliderPos*/,
                                           float /*maxSliderPos*/,
                                           juce::Slider::SliderStyle style,
                                           juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height));
    const bool isVertical = (style == juce::Slider::LinearVertical || style == juce::Slider::LinearBarVertical);

    if (isVertical)
    {
        const float trackW = 5.0f;
        const float cx = bounds.getCentreX();
        const auto track = juce::Rectangle<float>(cx - trackW * 0.5f, bounds.getY() + 6.0f,
                                                  trackW, bounds.getHeight() - 12.0f);
        g.setColour(Palette::borderDark);
        g.fillRoundedRectangle(track, 2.0f);

        // Filled amber level from bottom to sliderPos
        const float clampedPos = juce::jlimit(track.getY(), track.getBottom(), sliderPos);
        const auto fill = juce::Rectangle<float>(track.getX() + 1.0f, clampedPos,
                                                 track.getWidth() - 2.0f, track.getBottom() - clampedPos);
        g.setColour(Palette::amberGlow.withAlpha(0.8f));
        g.fillRoundedRectangle(fill, 1.0f);

        // Fader cap
        const float capW = std::min(bounds.getWidth() - 2.0f, 18.0f);
        const float capH = 9.0f;
        const auto cap = juce::Rectangle<float>(cx - capW * 0.5f, clampedPos - capH * 0.5f, capW, capH);
        g.setColour(Palette::borderDark);
        g.fillRoundedRectangle(cap.expanded(1.0f), 2.0f);
        g.setColour(Palette::knobRing);
        g.fillRoundedRectangle(cap, 1.5f);
        g.setColour(Palette::borderDark);
        g.drawLine(cap.getX() + 2.0f, cap.getCentreY(), cap.getRight() - 2.0f, cap.getCentreY(), 1.3f);
    }
    else
    {
        // Horizontal slider (e.g., Index 0-127)
        const float trackH = 6.0f;
        const float cy = bounds.getCentreY();
        const auto track = juce::Rectangle<float>(bounds.getX() + 6.0f, cy - trackH * 0.5f,
                                                  bounds.getWidth() - 12.0f, trackH);
        g.setColour(Palette::lcdBg);
        g.fillRoundedRectangle(track, 2.5f);
        g.setColour(Palette::borderDark);
        g.drawRoundedRectangle(track, 2.5f, 1.0f);

        const float clampedPos = juce::jlimit(track.getX(), track.getRight(), sliderPos);
        const auto fill = juce::Rectangle<float>(track.getX() + 1.0f, track.getY() + 1.5f,
                                                 clampedPos - track.getX(), track.getHeight() - 3.0f);
        g.setColour(Palette::amberGlow);
        g.fillRoundedRectangle(fill, 1.5f);

        const float capW = 11.0f;
        const float capH = std::min(bounds.getHeight() - 2.0f, 16.0f);
        const auto cap = juce::Rectangle<float>(clampedPos - capW * 0.5f, cy - capH * 0.5f, capW, capH);
        g.setColour(Palette::borderDark);
        g.fillRoundedRectangle(cap.expanded(1.0f), 2.0f);
        g.setColour(Palette::knobRing);
        g.fillRoundedRectangle(cap, 1.5f);
        g.setColour(Palette::borderDark);
        g.drawLine(cap.getCentreX(), cap.getY() + 2.0f, cap.getCentreX(), cap.getBottom() - 2.0f, 1.3f);
    }

    juce::ignoreUnused(slider);
}

void MalstromLookAndFeel::drawToggleButton(juce::Graphics& g,
                                           juce::ToggleButton& button,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool /*shouldDrawButtonAsDown*/)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const bool isOn = button.getToggleState();

    // Recessed hardware bezel
    g.setColour(Palette::panelDark);
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(shouldDrawButtonAsHighlighted ? Palette::borderLight : Palette::borderDark);
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);

    const float ledR = 4.0f;
    const float ledX = bounds.getX() + 7.5f;
    const float ledY = bounds.getCentreY();

    if (isOn)
    {
        g.setColour(Palette::amberGlow.withAlpha(0.35f));
        g.fillEllipse(ledX - ledR * 1.6f, ledY - ledR * 1.6f, ledR * 3.2f, ledR * 3.2f);
        g.setColour(Palette::amberBright);
    }
    else
    {
        g.setColour(Palette::amberDim);
    }
    g.fillEllipse(ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);

    g.setColour(isOn ? Palette::amberBright : Palette::labelMuted);
    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    const auto textRect = bounds.withTrimmedLeft(15.0f).withTrimmedRight(3.0f);
    g.drawFittedText(button.getButtonText(), textRect.toNearestInt(), juce::Justification::centredLeft, 1);
}

void MalstromLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                               juce::Button& button,
                                               const juce::Colour& backgroundColour,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    auto col = backgroundColour;
    if (shouldDrawButtonAsDown)
        col = col.darker(0.25f);
    else if (shouldDrawButtonAsHighlighted)
        col = col.brighter(0.15f);

    g.setColour(col);
    g.fillRoundedRectangle(bounds, 3.0f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(bounds, 3.0f, 1.0f);
}

} // namespace graintable::ui
