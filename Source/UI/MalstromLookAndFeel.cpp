#include "UI/MalstromLookAndFeel.h"

#include <cmath>

namespace graintable::ui
{

namespace
{
inline float quickHash01(std::uint32_t x) noexcept
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return static_cast<float>(x & 0xFFFFu) / 65535.0f;
}
} // namespace

void fillTexturedPlate(juce::Graphics& g,
                       juce::Rectangle<float> area,
                       juce::Colour topCol,
                       juce::Colour botCol,
                       float noiseStrength,
                       std::uint32_t seed)
{
    juce::ColourGradient grad(topCol, area.getX(), area.getY(),
                              botCol, area.getX(), area.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRect(area);

    const int w = std::max(1, static_cast<int>(std::ceil(area.getWidth())));
    const int h = std::max(1, static_cast<int>(std::ceil(area.getHeight())));
    juce::Image tex(juce::Image::ARGB, w, h, true);
    {
        juce::Image::BitmapData bd(tex, juce::Image::BitmapData::writeOnly);
        for (int py = 0; py < h; ++py)
        {
            const float rowStreak = (quickHash01(seed + static_cast<std::uint32_t>(py * 7919)) - 0.5f) * 0.45f;
            for (int px = 0; px < w; ++px)
            {
                const float fine = quickHash01(seed ^ (static_cast<std::uint32_t>(px) * 2654435761u
                                                     + static_cast<std::uint32_t>(py) * 374761393u)) - 0.5f;
                // Coarse mottled patina patch
                const int cx = px / 6;
                const int cy = py / 6;
                const float coarse = quickHash01(seed + static_cast<std::uint32_t>(cx * 1597 + cy * 3571)) - 0.5f;
                const float delta = (fine * 0.65f + rowStreak + coarse * 0.55f) * noiseStrength;
                const auto a = static_cast<juce::uint8>(std::clamp(std::abs(delta) * 255.0f, 0.0f, 48.0f));
                const juce::Colour tint = (delta >= 0.0f)
                    ? juce::Colours::white.withAlpha(a)
                    : juce::Colours::black.withAlpha(a);
                bd.setPixelColour(px, py, tint);
            }
        }
    }
    g.drawImageAt(tex, static_cast<int>(area.getX()), static_cast<int>(area.getY()));
}

void drawBevelGroove(juce::Graphics& g, juce::Rectangle<float> r, bool recessed)
{
    const auto topCol = recessed ? juce::Colours::black.withAlpha(0.55f) : Palette::borderLight.withAlpha(0.55f);
    const auto botCol = recessed ? Palette::borderLight.withAlpha(0.32f) : juce::Colours::black.withAlpha(0.45f);
    g.setColour(topCol);
    g.drawHorizontalLine(static_cast<int>(r.getY()), r.getX(), r.getRight());
    g.drawVerticalLine(static_cast<int>(r.getX()), r.getY(), r.getBottom());
    g.setColour(botCol);
    g.drawHorizontalLine(static_cast<int>(r.getBottom() - 1.0f), r.getX(), r.getRight());
    g.drawVerticalLine(static_cast<int>(r.getRight() - 1.0f), r.getY(), r.getBottom());
}

void drawDiagonalFilterPod(juce::Graphics& g,
                           juce::Point<float> resCentre, float resRadius,
                           juce::Point<float> freqCentre, float freqRadius)
{
    // Authentic Malström diagonal figure-8 forest-green pod hugging res (small) and freq (large)
    const float r1 = resRadius + 6.0f;
    const float r2 = freqRadius + 7.0f;
    const float dx = freqCentre.x - resCentre.x;
    const float dy = freqCentre.y - resCentre.y;
    const float dist = std::max(1.0f, std::hypot(dx, dy));
    const float nx = -dy / dist;
    const float ny = dx / dist;

    juce::Path pod;
    pod.addEllipse(resCentre.x - r1, resCentre.y - r1, r1 * 2.0f, r1 * 2.0f);
    pod.addEllipse(freqCentre.x - r2, freqCentre.y - r2, r2 * 2.0f, r2 * 2.0f);

    juce::Path bridge;
    bridge.startNewSubPath(resCentre.x + nx * (r1 * 0.88f), resCentre.y + ny * (r1 * 0.88f));
    bridge.lineTo(freqCentre.x + nx * (r2 * 0.88f), freqCentre.y + ny * (r2 * 0.88f));
    bridge.lineTo(freqCentre.x - nx * (r2 * 0.88f), freqCentre.y - ny * (r2 * 0.88f));
    bridge.lineTo(resCentre.x - nx * (r1 * 0.88f), resCentre.y - ny * (r1 * 0.88f));
    bridge.closeSubPath();

    g.setColour(Palette::wellGreenBot);
    g.fillPath(pod);
    g.fillPath(bridge);

    g.setColour(Palette::borderLight.withAlpha(0.28f));
    g.strokePath(pod, juce::PathStrokeType(1.0f));
    g.setColour(Palette::labelDark.withAlpha(0.65f));
    g.drawEllipse(resCentre.x - r1, resCentre.y - r1, r1 * 2.0f, r1 * 2.0f, 1.0f);
    g.drawEllipse(freqCentre.x - r2, freqCentre.y - r2, r2 * 2.0f, r2 * 2.0f, 1.0f);
}

void drawGothicMalstromLogo(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    // Bespoke crisp blackletter/gothic vector wordmark "Malström" (100% original paths)
    const float w = 230.0f;
    const float h = 44.0f;
    juce::Path logo;

    auto addDiamond = [&](float cx, float cy, float rx, float ry)
    {
        logo.startNewSubPath(cx, cy - ry);
        logo.lineTo(cx + rx, cy);
        logo.lineTo(cx, cy + ry);
        logo.lineTo(cx - rx, cy);
        logo.closeSubPath();
    };

    auto addStem = [&](float x, float y1, float y2, float thickness = 4.8f)
    {
        logo.startNewSubPath(x - thickness * 0.5f, y1 + 3.0f);
        logo.lineTo(x + thickness * 0.5f, y1);
        logo.lineTo(x + thickness * 0.5f, y2 - 3.0f);
        logo.lineTo(x - thickness * 0.5f, y2);
        logo.closeSubPath();
    };

    // Capital Gothic 'M'
    addStem(12.0f, 10.0f, 38.0f, 5.2f);
    addStem(26.0f, 10.0f, 38.0f, 5.2f);
    addStem(40.0f, 10.0f, 38.0f, 5.2f);
    // Serif hooks on M
    logo.addRectangle(6.0f, 7.0f, 11.0f, 4.0f);
    logo.startNewSubPath(10.0f, 11.0f);
    logo.lineTo(26.0f, 7.0f);
    logo.lineTo(41.0f, 10.0f);
    logo.lineTo(41.0f, 14.5f);
    logo.lineTo(26.0f, 11.5f);
    logo.lineTo(10.0f, 15.0f);
    logo.closeSubPath();
    addDiamond(12.0f, 37.5f, 4.0f, 2.5f);
    addDiamond(26.0f, 37.5f, 4.0f, 2.5f);
    addDiamond(40.5f, 37.5f, 4.5f, 2.8f);

    // 'a' (double-story gothic 'a' hook + lower bowl so it never reads as 'o')
    addStem(53.0f, 25.0f, 36.5f, 4.4f); // lower-left bowl stem
    addStem(65.0f, 17.5f, 37.5f, 4.6f); // right vertical stem
    logo.startNewSubPath(52.0f, 18.5f); // top gothic arch hood
    logo.lineTo(66.5f, 16.0f);
    logo.lineTo(66.5f, 20.5f);
    logo.lineTo(54.0f, 22.5f);
    logo.closeSubPath();
    logo.startNewSubPath(52.0f, 25.5f); // mid crossbar forming lower bowl
    logo.lineTo(66.0f, 24.0f);
    logo.lineTo(66.0f, 27.5f);
    logo.lineTo(52.0f, 29.0f);
    logo.closeSubPath();
    logo.startNewSubPath(52.0f, 34.5f); // bottom bowl base + right foot spur
    logo.lineTo(68.5f, 32.0f);
    logo.lineTo(68.5f, 36.5f);
    logo.lineTo(53.0f, 38.0f);
    logo.closeSubPath();

    // 'l'
    addStem(77.0f, 8.0f, 37.0f, 4.6f);
    addDiamond(76.0f, 8.5f, 4.0f, 2.5f);
    addDiamond(78.5f, 37.0f, 4.5f, 2.5f);

    // 's'
    addStem(90.0f, 18.5f, 27.5f, 4.4f);
    addStem(101.0f, 25.5f, 36.5f, 4.4f);
    logo.startNewSubPath(88.0f, 18.0f);
    logo.lineTo(103.0f, 16.5f);
    logo.lineTo(103.0f, 20.5f);
    logo.lineTo(88.0f, 22.0f);
    logo.closeSubPath();
    logo.startNewSubPath(88.0f, 25.0f);
    logo.lineTo(103.0f, 27.5f);
    logo.lineTo(103.0f, 31.0f);
    logo.lineTo(88.0f, 28.5f);
    logo.closeSubPath();
    logo.startNewSubPath(88.0f, 34.5f);
    logo.lineTo(103.0f, 33.0f);
    logo.lineTo(103.0f, 37.5f);
    logo.lineTo(88.0f, 38.5f);
    logo.closeSubPath();

    // 't'
    addStem(116.0f, 10.5f, 37.0f, 4.6f);
    logo.startNewSubPath(109.0f, 17.5f);
    logo.lineTo(123.5f, 16.5f);
    logo.lineTo(123.5f, 20.5f);
    logo.lineTo(109.0f, 21.5f);
    logo.closeSubPath();
    addDiamond(118.0f, 37.0f, 4.5f, 2.5f);

    // 'r'
    addStem(132.0f, 17.5f, 37.0f, 4.6f);
    logo.startNewSubPath(132.0f, 20.0f);
    logo.lineTo(143.0f, 16.5f);
    logo.lineTo(145.5f, 20.5f);
    logo.lineTo(132.0f, 24.5f);
    logo.closeSubPath();
    addDiamond(133.5f, 37.0f, 4.0f, 2.4f);

    // 'ö' with classic gothic twin diamond umlaut dots
    addStem(154.0f, 18.5f, 36.5f, 4.5f);
    addStem(167.0f, 18.5f, 36.5f, 4.5f);
    logo.startNewSubPath(152.0f, 18.5f);
    logo.lineTo(169.0f, 16.5f);
    logo.lineTo(169.0f, 20.5f);
    logo.lineTo(152.0f, 22.5f);
    logo.closeSubPath();
    logo.startNewSubPath(152.0f, 34.5f);
    logo.lineTo(169.0f, 32.5f);
    logo.lineTo(169.0f, 36.5f);
    logo.lineTo(152.0f, 38.5f);
    logo.closeSubPath();
    addDiamond(155.5f, 10.5f, 3.0f, 3.0f);
    addDiamond(165.5f, 10.5f, 3.0f, 3.0f);

    // 'm'
    addStem(180.0f, 18.0f, 37.0f, 4.5f);
    addStem(194.0f, 18.0f, 37.0f, 4.5f);
    addStem(208.0f, 18.0f, 37.0f, 4.5f);
    logo.startNewSubPath(178.0f, 18.5f);
    logo.lineTo(195.0f, 16.5f);
    logo.lineTo(210.0f, 18.5f);
    logo.lineTo(210.0f, 22.5f);
    logo.lineTo(195.0f, 20.5f);
    logo.lineTo(178.0f, 22.5f);
    logo.closeSubPath();
    addDiamond(180.0f, 37.0f, 3.8f, 2.4f);
    addDiamond(194.0f, 37.0f, 3.8f, 2.4f);
    addDiamond(209.5f, 37.0f, 4.5f, 2.6f);

    const float scaleX = bounds.getWidth() / w;
    const float scaleY = bounds.getHeight() / h;
    const float s = std::min(scaleX, scaleY);
    const float ox = bounds.getX() + (bounds.getWidth() - w * s) * 0.5f;
    const float oy = bounds.getY() + (bounds.getHeight() - h * s) * 0.5f;

    juce::Path shadow(logo);
    shadow.applyTransform(juce::AffineTransform::scale(s).translated(ox + 1.5f, oy + 2.0f));
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.fillPath(shadow);

    logo.applyTransform(juce::AffineTransform::scale(s).translated(ox, oy));
    g.setColour(Palette::labelLight);
    g.fillPath(logo);
}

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
                                               static_cast<float>(width), static_cast<float>(height)).reduced(1.0f);
    const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.34f;
    const auto centre = bounds.getCentre();
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const bool isBipolar = slider.getProperties().getWithDefault("bipolar", false);
    const int colorTag = slider.getProperties().getWithDefault("knobColor", 0);

    juce::Colour capCol = Palette::knobCream;
    if (colorTag == 1)      capCol = Palette::knobYellow;
    else if (colorTag == 2) capCol = Palette::knobLime;
    else if (colorTag == 3) capCol = Palette::knobTeal;
    else if (colorTag == 4) capCol = Palette::knobDark;

    // Pale silkscreened dial scale ring + 11 crisp hardware dots (classic Malström look)
    const float rDot = radius + 2.8f;
    {
        juce::Path scaleArc;
        scaleArc.addCentredArc(centre.x, centre.y, rDot, rDot, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(Palette::borderLight.withAlpha(0.55f));
        g.strokePath(scaleArc, juce::PathStrokeType(1.1f));
    }

    constexpr int numTicks = 11;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
        const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const bool isCenter = (i == numTicks / 2);
        const float dx = centre.x + rDot * std::sin(tickAngle);
        const float dy = centre.y - rDot * std::cos(tickAngle);
        const float dotSz = (isCenter && isBipolar) ? 2.4f : 1.7f;

        g.setColour((isCenter && isBipolar) ? Palette::amberGlow.darker(0.15f) : Palette::labelDark.withAlpha(0.90f));
        g.fillEllipse(dx - dotSz * 0.5f, dy - dotSz * 0.5f, dotSz, dotSz);
    }

    // Cast hardware shadow downward-right
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillEllipse(centre.x - radius + 1.4f, centre.y - radius + 1.9f, radius * 2.0f, radius * 2.0f);

    // Machined dark scalloped skirt
    const auto knobArea = juce::Rectangle<float>(centre.x - radius, centre.y - radius,
                                                 radius * 2.0f, radius * 2.0f);
    juce::ColourGradient skirtGrad(Palette::knobBody.brighter(0.25f), centre.x - radius * 0.4f, centre.y - radius * 0.7f,
                                   Palette::knobBody.darker(0.45f), centre.x + radius * 0.5f, centre.y + radius * 0.8f, false);
    g.setGradientFill(skirtGrad);
    g.fillEllipse(knobArea);
    g.setColour(Palette::labelDark);
    g.drawEllipse(knobArea, 1.0f);

    // Subtle metallic rim highlight
    g.setColour(Palette::borderLight.withAlpha(0.22f));
    g.drawEllipse(knobArea.reduced(1.0f), 0.7f);

    // Colored top cap with convex gradient bevel
    const float topR = radius * 0.78f;
    const auto topArea = juce::Rectangle<float>(centre.x - topR, centre.y - topR, topR * 2.0f, topR * 2.0f);
    juce::ColourGradient capGrad(capCol.brighter(0.20f), centre.x - topR * 0.35f, centre.y - topR * 0.85f,
                                 capCol.darker(0.22f), centre.x + topR * 0.35f, centre.y + topR * 0.85f, false);
    g.setGradientFill(capGrad);
    g.fillEllipse(topArea);
    g.setColour(capCol.darker(0.55f));
    g.drawEllipse(topArea, 0.9f);

    // Machined pointer indicator (light on dark charcoal knob, dark on bright knobs)
    const float px1 = centre.x + radius * 0.14f * std::sin(angle);
    const float py1 = centre.y - radius * 0.14f * std::cos(angle);
    const float px2 = centre.x + radius * 0.82f * std::sin(angle);
    const float py2 = centre.y - radius * 0.82f * std::cos(angle);
    g.setColour(colorTag == 4 ? Palette::knobCream : Palette::labelDark);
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
    const bool inGreenWell = slider.getProperties().getWithDefault("inGreenWell", false);

    if (isVertical)
    {
        const float trackW = 3.5f;
        const float cx = bounds.getCentreX();
        const auto track = juce::Rectangle<float>(cx - trackW * 0.5f, bounds.getY() + 5.0f,
                                                  trackW, bounds.getHeight() - 10.0f);

        // Hardware tick ladder (light pale ticks on dark green ADSR wells, dark ticks on sage faceplate)
        const auto tickCol = inGreenWell ? Palette::faceplateTop.withAlpha(0.55f) : Palette::labelDark.withAlpha(0.65f);
        for (int t = 0; t <= 8; ++t)
        {
            const float ty = track.getY() + (static_cast<float>(t) / 8.0f) * track.getHeight();
            const float half = (t % 2 == 0) ? 7.5f : 4.5f;
            g.setColour(tickCol);
            g.drawHorizontalLine(static_cast<int>(ty), cx - half, cx + half);
        }

        // Recessed slot
        g.setColour(Palette::lcdBg);
        g.fillRect(track);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.drawRect(track, 0.8f);

        const float clampedPos = juce::jlimit(track.getY(), track.getBottom(), sliderPos);
        const float capW = std::min(bounds.getWidth() - 1.0f, 17.0f);
        const float capH = 9.0f;
        const auto cap = juce::Rectangle<float>(cx - capW * 0.5f, clampedPos - capH * 0.5f, capW, capH);

        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(cap.translated(1.0f, 1.8f), 1.5f);
        juce::ColourGradient capGrad(Palette::knobBody.brighter(0.32f), cap.getX(), cap.getY(),
                                     Palette::knobBody.darker(0.42f), cap.getX(), cap.getBottom(), false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cap, 1.5f);
        g.setColour(Palette::labelDark);
        g.drawRoundedRectangle(cap, 1.5f, 0.9f);
        g.setColour(Palette::labelLight);
        g.drawLine(cap.getX() + 2.0f, cap.getCentreY(), cap.getRight() - 2.0f, cap.getCentreY(), 1.4f);
    }
    else
    {
        // Horizontal "index" slider sitting inside rounded green trough with diagonal hatch pattern
        const float cy = bounds.getCentreY();
        const auto well = bounds.reduced(2.0f, 3.0f);
        g.setColour(Palette::wellGreenBot);
        g.fillRoundedRectangle(well, well.getHeight() * 0.45f);
        {
            juce::Graphics::ScopedSaveState ss(g);
            juce::Path clipP;
            clipP.addRoundedRectangle(well.reduced(1.0f), well.getHeight() * 0.42f);
            g.reduceClipRegion(clipP);
            g.setColour(Palette::wellGreenTop.brighter(0.18f).withAlpha(0.42f));
            for (float hx = well.getX() - 16.0f; hx < well.getRight() + 16.0f; hx += 6.0f)
                g.drawLine(hx, well.getBottom(), hx + 12.0f, well.getY(), 1.6f);
        }
        drawBevelGroove(g, well, true);

        const float trackH = 4.0f;
        const auto track = juce::Rectangle<float>(well.getX() + 7.0f, cy - trackH * 0.5f,
                                                  well.getWidth() - 14.0f, trackH);

        for (int t = 0; t <= 12; ++t)
        {
            const float tx = track.getX() + (static_cast<float>(t) / 12.0f) * track.getWidth();
            const float len = (t % 3 == 0) ? 7.0f : 4.5f;
            g.setColour(Palette::faceplateTop.withAlpha(t % 3 == 0 ? 0.55f : 0.35f));
            g.drawVerticalLine(static_cast<int>(tx), cy - len, cy + len);
        }

        g.setColour(Palette::lcdBg);
        g.fillRect(track);

        const float clampedPos = juce::jlimit(track.getX(), track.getRight(), sliderPos);
        const float capW = 9.0f;
        const float capH = std::min(bounds.getHeight() - 2.0f, 16.0f);
        const auto cap = juce::Rectangle<float>(clampedPos - capW * 0.5f, cy - capH * 0.5f, capW, capH);

        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(cap.translated(1.0f, 1.5f), 1.5f);
        juce::ColourGradient capGrad(Palette::knobBody.brighter(0.32f), cap.getX(), cap.getY(),
                                     Palette::knobBody.darker(0.42f), cap.getX(), cap.getBottom(), false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cap, 1.5f);
        g.setColour(Palette::labelDark);
        g.drawRoundedRectangle(cap, 1.5f, 0.9f);
        g.setColour(Palette::labelLight);
        g.drawLine(cap.getCentreX(), cap.getY() + 2.0f, cap.getCentreX(), cap.getBottom() - 2.0f, 1.4f);
    }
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
        g.fillRoundedRectangle(sq, 1.8f);
        g.setColour(shouldDrawButtonAsHighlighted ? Palette::borderLight : Palette::labelDark);
        g.drawRoundedRectangle(sq, 1.8f, 1.0f);

        const auto led = sq.reduced(2.6f);
        if (isOn)
        {
            g.setColour(Palette::amberGlow.withAlpha(0.50f));
            g.fillRoundedRectangle(led.expanded(1.0f), 1.2f);
            g.setColour(Palette::amberBright);
        }
        else
        {
            g.setColour(Palette::amberDim.darker(0.25f));
        }
        g.fillRoundedRectangle(led, 0.9f);
        return;
    }

    // 2. Classic Malström small recessed capsule with amber slit LED & label silkscreened BELOW ("1-shot", "sync", "env", "kbd", "inv", "KEYS")
    if (button.getProperties().getWithDefault("hardwareSmall", false))
    {
        const float btnW = std::min(bounds.getWidth() - 2.0f, 34.0f);
        const float btnH = 14.0f;
        const auto cap = juce::Rectangle<float>(bounds.getCentreX() - btnW * 0.5f, bounds.getY() + 1.0f, btnW, btnH);

        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(cap.expanded(0.7f), 2.2f);
        juce::ColourGradient grad(Palette::silverBtnTop, cap.getX(), cap.getY(),
                                  Palette::silverBtnBot, cap.getX(), cap.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(cap, 2.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? Palette::labelDark : Palette::borderDark);
        g.drawRoundedRectangle(cap, 2.0f, 0.9f);

        const auto slit = cap.withSizeKeepingCentre(11.0f, 3.8f);
        g.setColour(Palette::labelDark);
        g.fillRect(slit.expanded(0.8f));
        g.setColour(isOn ? Palette::amberBright : Palette::amberDim);
        g.fillRect(slit);

        const bool lightText = button.getProperties().getWithDefault("lightText", false);
        g.setColour(lightText ? Palette::labelLight : Palette::labelDark);
        g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
        const auto lblRect = bounds.withTrimmedTop(btnH + 2.0f);
        g.drawFittedText(button.getButtonText(), lblRect.toNearestInt(), juce::Justification::centred, 1, 0.72f);
        return;
    }

    // 3. Compact "legato" side-labeled hardware button (small silver LED button on left + label on faceplate right)
    if (button.getProperties().getWithDefault("hardwareSide", false))
    {
        const auto cap = juce::Rectangle<float>(bounds.getX() + 1.0f, bounds.getCentreY() - 7.0f, 28.0f, 14.0f);
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(cap.expanded(0.7f), 2.2f);
        juce::ColourGradient grad(Palette::silverBtnTop, cap.getX(), cap.getY(),
                                  Palette::silverBtnBot, cap.getX(), cap.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(cap, 2.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? Palette::labelDark : Palette::borderDark);
        g.drawRoundedRectangle(cap, 2.0f, 0.9f);

        const auto slit = cap.withSizeKeepingCentre(10.0f, 3.8f);
        g.setColour(Palette::labelDark);
        g.fillRect(slit.expanded(0.8f));
        g.setColour(isOn ? Palette::amberBright : Palette::amberDim);
        g.fillRect(slit);

        g.setColour(Palette::labelDark);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.drawFittedText(button.getButtonText(), bounds.withTrimmedLeft(33.0f).toNearestInt(),
                         juce::Justification::centredLeft, 1, 0.75f);
        return;
    }

    // 4. Fallback standard silver pushbutton with left slit LED
    juce::ColourGradient btnGrad(Palette::silverBtnTop, bounds.getX(), bounds.getY(),
                                 Palette::silverBtnBot, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(btnGrad);
    g.fillRoundedRectangle(bounds, 2.5f);
    g.setColour(shouldDrawButtonAsHighlighted ? Palette::labelDark : Palette::borderDark);
    g.drawRoundedRectangle(bounds, 2.5f, 1.0f);

    const auto slit = juce::Rectangle<float>(bounds.getX() + 5.0f, bounds.getCentreY() - 2.0f, 8.0f, 4.0f);
    g.setColour(Palette::labelDark);
    g.fillRect(slit.expanded(0.8f));
    g.setColour(isOn ? Palette::amberBright : Palette::amberDim);
    g.fillRect(slit);

    g.setColour(Palette::labelDark);
    g.setFont(juce::FontOptions(9.8f, juce::Font::bold));
    g.drawFittedText(button.getButtonText(), bounds.withTrimmedLeft(15.5f).withTrimmedRight(3.0f).toNearestInt(),
                     juce::Justification::centredLeft, 1, 0.72f);
}

void MalstromLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                               juce::Button& button,
                                               const juce::Colour& /*backgroundColour*/,
                                               bool shouldDrawButtonAsHighlighted,
                                               bool shouldDrawButtonAsDown)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);

    if (button.getProperties().getWithDefault("lcdButton", false))
    {
        g.setColour(Palette::lcdBg);
        g.fillRoundedRectangle(bounds, 2.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? Palette::lcdGreenDim : Palette::stripGreenDark);
        g.drawRoundedRectangle(bounds, 2.0f, 1.2f);
        return;
    }

    if (button.getProperties().getWithDefault("hardwareModeBtn", false))
    {
        const float btnW = std::min(bounds.getWidth() - 2.0f, 36.0f);
        const auto cap = juce::Rectangle<float>(bounds.getX() + 2.0f, bounds.getY() + 1.0f, btnW, 13.0f);
        auto top = Palette::silverBtnTop;
        auto bot = Palette::silverBtnBot;
        if (shouldDrawButtonAsDown) { top = top.darker(0.18f); bot = bot.darker(0.18f); }
        else if (shouldDrawButtonAsHighlighted) { top = top.brighter(0.08f); bot = bot.brighter(0.08f); }

        juce::ColourGradient grad(top, cap.getX(), cap.getY(), bot, cap.getX(), cap.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(cap, 2.0f);
        g.setColour(Palette::borderDark);
        g.drawRoundedRectangle(cap, 2.0f, 0.9f);

        // Dark recessed horizontal slit on top of hardware "mode" button
        const auto slit = cap.withSizeKeepingCentre(10.0f, 3.0f);
        g.setColour(Palette::labelDark);
        g.fillRect(slit);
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

    juce::ColourGradient grad(top, bounds.getX(), bounds.getY(), bot, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(bounds, 2.0f);
    g.setColour(Palette::borderDark);
    g.drawRoundedRectangle(bounds, 2.0f, 0.9f);
    g.setColour(Palette::borderLight.withAlpha(0.55f));
    g.drawHorizontalLine(static_cast<int>(bounds.getY() + 1.0f), bounds.getX() + 2.0f, bounds.getRight() - 2.0f);
}

void MalstromLookAndFeel::drawButtonText(juce::Graphics& g,
                                         juce::TextButton& button,
                                         bool /*shouldDrawButtonAsHighlighted*/,
                                         bool /*shouldDrawButtonAsDown*/)
{
    const auto text = button.getButtonText();

    if (button.getProperties().getWithDefault("hardwareModeBtn", false))
    {
        g.setColour(Palette::labelDark);
        g.setFont(juce::FontOptions(9.2f, juce::Font::bold));
        const float btnW = std::min(button.getWidth() - 3.0f, 36.0f);
        const auto lblRect = juce::Rectangle<int>(2, 14, static_cast<int>(btnW), std::max(10, button.getHeight() - 14));
        g.drawFittedText("mode", lblRect, juce::Justification::centred, 1);
        return;
    }

    if (button.getProperties().getWithDefault("iconFolder", false))
    {
        const auto r = button.getLocalBounds().toFloat().reduced(5.0f, 5.5f);
        juce::Path p;
        p.startNewSubPath(r.getX(), r.getY() + 2.0f);
        p.lineTo(r.getX() + r.getWidth() * 0.42f, r.getY() + 2.0f);
        p.lineTo(r.getX() + r.getWidth() * 0.55f, r.getY());
        p.lineTo(r.getRight(), r.getY());
        p.lineTo(r.getRight(), r.getBottom());
        p.lineTo(r.getX(), r.getBottom());
        p.closeSubPath();
        g.setColour(Palette::labelDark);
        g.strokePath(p, juce::PathStrokeType(1.3f));
        return;
    }

    if (button.getProperties().getWithDefault("iconSave", false))
    {
        const auto r = button.getLocalBounds().toFloat().reduced(5.0f, 5.0f);
        g.setColour(Palette::labelDark);
        g.drawRect(r, 1.2f);
        g.fillRect(r.getX() + 2.5f, r.getY() + 1.0f, r.getWidth() - 5.0f, r.getHeight() * 0.40f);
        g.drawRect(r.getX() + 2.5f, r.getBottom() - r.getHeight() * 0.42f, r.getWidth() - 5.0f, r.getHeight() * 0.42f, 1.0f);
        return;
    }

    const bool isLcd = button.getProperties().getWithDefault("lcdButton", false);
    g.setColour(isLcd ? Palette::lcdGreen : Palette::labelDark);

    if (text == "<" || text == ">" || text == "^" || text == "v")
    {
        const auto c = button.getLocalBounds().toFloat().getCentre();
        const float r = std::min(button.getWidth(), button.getHeight()) * 0.24f;
        juce::Path tri;
        if (text == "<")      tri.addTriangle(c.x - r, c.y, c.x + r * 0.75f, c.y - r, c.x + r * 0.75f, c.y + r);
        else if (text == ">") tri.addTriangle(c.x + r, c.y, c.x - r * 0.75f, c.y - r, c.x - r * 0.75f, c.y + r);
        else if (text == "^") tri.addTriangle(c.x, c.y - r, c.x - r, c.y + r * 0.75f, c.x + r, c.y + r * 0.75f);
        else                  tri.addTriangle(c.x, c.y + r, c.x - r, c.y - r * 0.75f, c.x + r, c.y - r * 0.75f);
        g.fillPath(tri);
        return;
    }

    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawFittedText(text, button.getLocalBounds().reduced(2, 1), juce::Justification::centred, 1, 0.72f);
}

} // namespace graintable::ui
