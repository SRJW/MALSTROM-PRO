#include "UI/MalstromLookAndFeel.h"

#include <cmath>

namespace graintable::ui
{

MalstromLookAndFeel::MalstromLookAndFeel()
{
    setColour(juce::TooltipWindow::backgroundColourId, Palette::lcdBg);
    setColour(juce::TooltipWindow::textColourId, Palette::lcdGreen);
    setColour(juce::TooltipWindow::outlineColourId, Palette::stripGreen);
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xffeef2e8));
    setColour(juce::PopupMenu::textColourId, Palette::labelDark);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::stripGreen);
    setColour(juce::PopupMenu::highlightedTextColourId, Palette::labelLight);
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
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.40f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool isBipolar = slider.getProperties().getWithDefault("bipolar", false);
    const int colorTag = slider.getProperties().getWithDefault("knobColor", 0);

    juce::Colour capCol = Palette::knobCream;
    if (colorTag == 1)      capCol = Palette::knobYellow;
    else if (colorTag == 2) capCol = Palette::knobLime;
    else if (colorTag == 3) capCol = Palette::knobTeal;

    // Silkscreened dark radial tick marks around perimeter
    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const bool isCenter = (i == numTicks / 2);
        const float rInner = radius + 1.5f;
        const float rOuter = radius + (isCenter && isBipolar ? 4.8f : 3.4f);
        const float x1 = centre.x + rInner * std::sin(tickAngle);
        const float y1 = centre.y - rInner * std::cos(tickAngle);
        const float x2 = centre.x + rOuter * std::sin(tickAngle);
        const float y2 = centre.y - rOuter * std::cos(tickAngle);

        g.setColour((isCenter && isBipolar) ? Palette::amberGlow : Palette::labelDark.withAlpha(0.75f));
        g.drawLine(x1, y1, x2, y2, (isCenter && isBipolar) ? 1.5f : 1.0f);
    }

    // Soft cast shadow downward-right like hardware panel
    g.setColour(juce::Colours::black.withAlpha(0.32f));
    g.fillEllipse(centre.x - radius + 1.2f, centre.y - radius + 1.8f, radius * 2.0f, radius * 2.0f);

    // Outer dark scalloped skirt
    const auto knobArea = juce::Rectangle<float>(centre.x - radius, centre.y - radius,
                                                 radius * 2.0f, radius * 2.0f);
    g.setColour(Palette::knobBody);
    g.fillEllipse(knobArea);
    g.setColour(Palette::labelDark);
    g.drawEllipse(knobArea, 1.0f);

    // Colored top face with gentle bevel gradient
    const float topR = radius * 0.80f;
    const auto topArea = juce::Rectangle<float>(centre.x - topR, centre.y - topR, topR * 2.0f, topR * 2.0f);
    juce::ColourGradient capGrad(capCol.brighter(0.18f), centre.x, centre.y - topR,
                                 capCol.darker(0.16f), centre.x, centre.y + topR, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(topArea);
    g.setColour(capCol.darker(0.45f));
    g.drawEllipse(topArea, 0.9f);

    // Crisp dark machined pointer notch
    const float px1 = centre.x + radius * 0.16f * std::sin(angle);
    const float py1 = centre.y - radius * 0.16f * std::cos(angle);
    const float px2 = centre.x + radius * 0.84f * std::sin(angle);
    const float py2 = centre.y - radius * 0.84f * std::cos(angle);
    g.setColour(Palette::labelDark);
    g.drawLine(px1, py1, px2, py2, 2.0f);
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
        const float trackW = 4.0f;
        const float cx = bounds.getCentreX();
        const auto track = juce::Rectangle<float>(cx - trackW * 0.5f, bounds.getY() + 6.0f,
                                                  trackW, bounds.getHeight() - 12.0f);

        // Crisp silkscreen tick ladder
        for (int t = 0; t <= 8; ++t)
        {
            const float ty = track.getY() + (static_cast<float>(t) / 8.0f) * track.getHeight();
            const float half = (t % 2 == 0) ? 7.5f : 4.5f;
            g.setColour(Palette::labelDark.withAlpha(t % 2 == 0 ? 0.65f : 0.40f));
            g.drawHorizontalLine(static_cast<int>(ty), cx - half, cx + half);
        }

        // Recessed slot
        g.setColour(Palette::lcdBg);
        g.fillRect(track);
        g.setColour(Palette::borderDark);
        g.drawRect(track, 0.8f);

        const float clampedPos = juce::jlimit(track.getY(), track.getBottom(), sliderPos);
        const float capW = std::min(bounds.getWidth() - 2.0f, 16.0f);
        const float capH = 9.0f;
        const auto cap = juce::Rectangle<float>(cx - capW * 0.5f, clampedPos - capH * 0.5f, capW, capH);

        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(cap.translated(0.8f, 1.4f), 1.5f);
        juce::ColourGradient capGrad(Palette::knobBody.brighter(0.28f), cap.getX(), cap.getY(),
                                     Palette::knobBody.darker(0.35f), cap.getX(), cap.getBottom(), false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cap, 1.5f);
        g.setColour(Palette::labelDark);
        g.drawRoundedRectangle(cap, 1.5f, 0.9f);
        g.setColour(Palette::silverBtnTop);
        g.drawLine(cap.getX() + 2.0f, cap.getCentreY(), cap.getRight() - 2.0f, cap.getCentreY(), 1.3f);
    }
    else
    {
        const float trackH = 4.5f;
        const float cy = bounds.getCentreY();
        const auto track = juce::Rectangle<float>(bounds.getX() + 6.0f, cy - trackH * 0.5f,
                                                  bounds.getWidth() - 12.0f, trackH);

        // Index tick ladder above & below horizontal slider
        for (int t = 0; t <= 12; ++t)
        {
            const float tx = track.getX() + (static_cast<float>(t) / 12.0f) * track.getWidth();
            const float len = (t % 3 == 0) ? 7.5f : 5.0f;
            g.setColour(Palette::labelDark.withAlpha(t % 3 == 0 ? 0.65f : 0.40f));
            g.drawVerticalLine(static_cast<int>(tx), cy - len, cy + len);
        }

        g.setColour(Palette::lcdBg);
        g.fillRect(track);
        g.setColour(Palette::borderDark);
        g.drawRect(track, 0.8f);

        const float clampedPos = juce::jlimit(track.getX(), track.getRight(), sliderPos);
        const float capW = 9.0f;
        const float capH = std::min(bounds.getHeight() - 2.0f, 15.0f);
        const auto cap = juce::Rectangle<float>(clampedPos - capW * 0.5f, cy - capH * 0.5f, capW, capH);

        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(cap.translated(0.8f, 1.4f), 1.5f);
        juce::ColourGradient capGrad(Palette::knobBody.brighter(0.28f), cap.getX(), cap.getY(),
                                     Palette::knobBody.darker(0.35f), cap.getX(), cap.getBottom(), false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cap, 1.5f);
        g.setColour(Palette::labelDark);
        g.drawRoundedRectangle(cap, 1.5f, 0.9f);
        g.setColour(Palette::silverBtnTop);
        g.drawLine(cap.getCentreX(), cap.getY() + 2.0f, cap.getCentreX(), cap.getBottom() - 2.0f, 1.3f);
    }

    juce::ignoreUnused(slider);
}

void MalstromLookAndFeel::drawToggleButton(juce::Graphics& g,
                                           juce::ToggleButton& button,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool /*shouldDrawButtonAsDown*/)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const bool isOn = button.getToggleState();

    // 1. Square amber LED power / routing switches (no text)
    if (button.getProperties().getWithDefault("powerSquare", false)
        || button.getProperties().getWithDefault("routeSquare", false))
    {
        const float side = std::min(bounds.getWidth(), bounds.getHeight());
        const auto sq = bounds.withSizeKeepingCentre(side, side);
        g.setColour(Palette::panelDark);
        g.fillRoundedRectangle(sq, 2.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? Palette::borderLight : Palette::labelDark);
        g.drawRoundedRectangle(sq, 2.0f, 1.0f);

        const auto led = sq.reduced(2.8f);
        if (isOn)
        {
            g.setColour(Palette::amberGlow.withAlpha(0.45f));
            g.fillRoundedRectangle(led.expanded(1.0f), 1.5f);
            g.setColour(Palette::amberBright);
        }
        else
        {
            g.setColour(Palette::amberDim.darker(0.2f));
        }
        g.fillRoundedRectangle(led, 1.0f);
        return;
    }

    // 2. Classic Malström metallic silver pushbutton with horizontal slit LED
    juce::ColourGradient btnGrad(Palette::silverBtnTop, bounds.getX(), bounds.getY(),
                                 Palette::silverBtnBot, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(btnGrad);
    g.fillRoundedRectangle(bounds, 2.5f);

    g.setColour(shouldDrawButtonAsHighlighted ? Palette::labelDark : Palette::borderDark);
    g.drawRoundedRectangle(bounds, 2.5f, 1.0f);
    g.setColour(Palette::borderLight.withAlpha(0.65f));
    g.drawHorizontalLine(static_cast<int>(bounds.getY() + 1.0f), bounds.getX() + 2.0f, bounds.getRight() - 2.0f);

    // Amber slit LED on left of silver button
    const auto slit = juce::Rectangle<float>(bounds.getX() + 5.0f, bounds.getCentreY() - 2.0f, 8.0f, 4.0f);
    g.setColour(Palette::labelDark);
    g.fillRect(slit.expanded(0.8f));
    g.setColour(isOn ? Palette::amberBright : Palette::amberDim);
    g.fillRect(slit);

    g.setColour(Palette::labelDark);
    g.setFont(juce::FontOptions(9.8f, juce::Font::bold));
    const auto textRect = bounds.withTrimmedLeft(15.5f).withTrimmedRight(3.0f);
    g.drawFittedText(button.getButtonText(), textRect.toNearestInt(), juce::Justification::centredLeft, 1, 0.72f);
}

void MalstromLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                               juce::Button& button,
                                               const juce::Colour& backgroundColour,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);

    if (button.getProperties().getWithDefault("lcdButton", false))
    {
        g.setColour(Palette::lcdBg);
        g.fillRoundedRectangle(bounds, 2.5f);
        g.setColour(shouldDrawButtonAsHighlighted ? Palette::lcdGreenDim : Palette::stripGreenDark);
        g.drawRoundedRectangle(bounds, 2.5f, 1.2f);
        return;
    }

    auto top = Palette::silverBtnTop;
    auto bot = Palette::silverBtnBot;
    if (shouldDrawButtonAsDown)
    {
        top = top.darker(0.18f);
        bot = bot.darker(0.18f);
    }
    else if (shouldDrawButtonAsHighlighted)
    {
        top = top.brighter(0.08f);
        bot = bot.brighter(0.08f);
    }
    juce::ignoreUnused(backgroundColour);

    juce::ColourGradient grad(top, bounds.getX(), bounds.getY(), bot, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(bounds, 2.5f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(bounds, 2.5f, 1.0f);
    g.setColour(Palette::borderLight.withAlpha(0.6f));
    g.drawHorizontalLine(static_cast<int>(bounds.getY() + 1.0f), bounds.getX() + 2.0f, bounds.getRight() - 2.0f);
}

void MalstromLookAndFeel::drawButtonText(juce::Graphics& g,
                                         juce::TextButton& button,
                                         bool /*shouldDrawButtonAsHighlighted*/,
                                         bool /*shouldDrawButtonAsDown*/)
{
    const auto text = button.getButtonText();
    const bool isLcd = button.getProperties().getWithDefault("lcdButton", false);
    const auto col = isLcd ? Palette::lcdGreen : Palette::labelDark;
    g.setColour(col);

    // Draw crisp vector arrows when button text is "<" or ">" or "^" or "v"
    if (text == "<" || text == ">" || text == "^" || text == "v")
    {
        const auto c = button.getLocalBounds().toFloat().getCentre();
        const float r = std::min(button.getWidth(), button.getHeight()) * 0.24f;
        juce::Path tri;
        if (text == "<")
        {
            tri.addTriangle(c.x - r, c.y, c.x + r * 0.75f, c.y - r, c.x + r * 0.75f, c.y + r);
        }
        else if (text == ">")
        {
            tri.addTriangle(c.x + r, c.y, c.x - r * 0.75f, c.y - r, c.x - r * 0.75f, c.y + r);
        }
        else if (text == "^")
        {
            tri.addTriangle(c.x, c.y - r, c.x - r, c.y + r * 0.75f, c.x + r, c.y + r * 0.75f);
        }
        else
        {
            tri.addTriangle(c.x, c.y + r, c.x - r, c.y - r * 0.75f, c.x + r, c.y - r * 0.75f);
        }
        g.fillPath(tri);
        return;
    }

    g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    g.drawFittedText(text, button.getLocalBounds().reduced(3, 1), juce::Justification::centred, 1, 0.75f);
}

} // namespace graintable::ui
