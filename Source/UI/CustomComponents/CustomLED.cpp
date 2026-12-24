#include "UI/CustomComponents/CustomLED.h"

#include <algorithm>
#include <cmath>

namespace graintable::ui
{

CustomLED::CustomLED(Style style, const juce::String& labelText)
    : style_(style),
      labelText_(labelText)
{
}

void CustomLED::setGlow(float intensity) noexcept
{
    const float clamped = std::clamp(intensity, 0.0f, 1.0f);
    if (std::abs(clamped - glow_) > 0.01f)
    {
        glow_ = clamped;
        repaint();
    }
}

void CustomLED::setStereoLevels(float left, float right) noexcept
{
    const float cl = std::clamp(left, 0.0f, 1.0f);
    const float cr = std::clamp(right, 0.0f, 1.0f);
    if (std::abs(cl - peakLeft_) > 0.015f || std::abs(cr - peakRight_) > 0.015f)
    {
        peakLeft_ = cl;
        peakRight_ = cr;
        repaint();
    }
}

void CustomLED::paint(juce::Graphics& g)
{
    if (style_ == Style::RoundIndicator)
    {
        const float cy = static_cast<float>(getHeight()) * 0.5f;
        const float cx = 7.0f;
        g.setColour(Palette::labelDark);
        g.fillEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
        if (glow_ > 0.05f)
        {
            g.setColour(Palette::amberGlow.withAlpha(0.45f * glow_));
            g.fillEllipse(cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
            g.setColour(Palette::amberBright);
        }
        else
        {
            g.setColour(Palette::amberDim);
        }
        g.fillEllipse(cx - 2.8f, cy - 2.8f, 5.6f, 5.6f);

        if (labelText_.isNotEmpty())
        {
            g.setColour(Palette::labelDark);
            g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
            g.drawText(labelText_, 16, 0, getWidth() - 16, getHeight(), juce::Justification::centredLeft);
        }
        return;
    }

    // 12-segment vertical Stereo Bar Meter
    const auto b = getLocalBounds().toFloat();
    g.setColour(Palette::lcdBg);
    g.fillRoundedRectangle(b, 2.0f);
    drawBevelGroove(g, b, true);

    const auto m = b.reduced(2.5f, 4.0f);
    constexpr int numSegs = 12;
    const float segH = (m.getHeight() - static_cast<float>(numSegs - 1)) / static_cast<float>(numSegs);
    const float colW = (m.getWidth() - 2.0f) * 0.5f;

    for (int ch = 0; ch < 2; ++ch)
    {
        const float lvl = (ch == 0) ? peakLeft_ : peakRight_;
        const float cx = m.getX() + static_cast<float>(ch) * (colW + 2.0f);
        const int litCount = static_cast<int>(std::round(lvl * static_cast<float>(numSegs)));

        for (int s = 0; s < numSegs; ++s)
        {
            const float sy = m.getBottom() - static_cast<float>(s + 1) * (segH + 1.0f);
            const bool lit = (s < litCount);
            juce::Colour col = (s >= numSegs - 2) ? Palette::ledRed
                             : (s >= numSegs - 4 ? Palette::amberBright : Palette::lcdGreen);
            g.setColour(lit ? col : Palette::lcdGrid.darker(0.35f));
            g.fillRect(cx, sy, colW, segH);
        }
    }
}

} // namespace graintable::ui
