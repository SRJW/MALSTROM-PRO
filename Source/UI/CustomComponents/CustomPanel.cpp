#include "UI/CustomComponents/CustomPanel.h"

#include <algorithm>
#include <cmath>

namespace graintable::ui
{

void CustomPanel::drawTexturedRackBackground(juce::Graphics& g,
                                             int totalW,
                                             int totalH,
                                             float rackHeight)
{
    const float w = static_cast<float>(totalW);
    g.fillAll(Palette::rackChassis);

    // Textured dark green-olive Rack Ears & bezel matching reference frame
    fillTexturedPlate(g, { 0.0f, 0.0f, w, rackHeight }, Palette::rackEar, Palette::rackEarDark, 0.055f, 0x101u);

    auto drawScrew = [&](float cx, float cy)
    {
        g.setColour(Palette::lcdBg);
        g.fillEllipse(cx - 5.2f, cy - 5.2f, 10.4f, 10.4f);
        g.setColour(Palette::knobRing);
        g.drawEllipse(cx - 4.7f, cy - 4.7f, 9.4f, 9.4f, 1.0f);
        g.drawLine(cx - 3.0f, cy - 2.0f, cx + 3.0f, cy + 2.0f, 1.4f);
    };

    const float earL = w * (20.0f / 1400.0f);
    const float earR = w * (1368.0f / 1400.0f);
    const float screwYTop = rackHeight * (16.0f / 520.0f);
    const float screwYBot = rackHeight - screwYTop;
    drawScrew(earL, screwYTop);
    drawScrew(earR, screwYTop);
    drawScrew(earL, screwYBot);
    drawScrew(earR, screwYBot);

    // Iconic worn cream-ivory tape label "MALSTROM 1" on left rack ear (x=28..50)
    {
        const auto tape = juce::Rectangle<float>(w * (28.0f / 1400.0f),
                                                 rackHeight * (152.0f / 520.0f),
                                                 w * (22.0f / 1400.0f),
                                                 rackHeight * (224.0f / 520.0f));
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(tape.translated(1.2f, 1.6f), 2.5f);
        fillTexturedPlate(g, tape, Palette::tapeCream, Palette::tapeCream.darker(0.08f), 0.03f, 0x55au);
        g.setColour(Palette::borderDark);
        g.drawRoundedRectangle(tape, 2.0f, 0.9f);

        juce::Graphics::ScopedSaveState ss(g);
        const float cx = tape.getCentreX();
        const float cy = tape.getCentreY();
        g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, cx, cy));
        g.setColour(Palette::labelDark);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("MALSTROM 1", static_cast<int>(cx - 85), static_cast<int>(cy - 9), 170, 18, juce::Justification::centred);
    }

    // Active sage-olive metallic faceplate (starts at x=54 matching reference!)
    const float fx = w * (54.0f / 1400.0f);
    const float fy = rackHeight * (6.0f / 520.0f);
    const float fw = w * (1282.0f / 1400.0f);
    const float fh = rackHeight - rackHeight * (20.0f / 520.0f);
    const auto plate = juce::Rectangle<float>(fx, fy, fw, fh);
    fillTexturedPlate(g, plate, Palette::faceplateTop, Palette::faceplateBottom, 0.045f, 0x7712u);
    drawBevelGroove(g, plate, false);

    // Subtle dark outer rim at bottom edge of rack unit
    g.setColour(Palette::rackChassis);
    g.fillRect(0.0f, rackHeight - 6.0f, w, 6.0f);
    juce::ignoreUnused(totalH);
}

void CustomPanel::drawModuleSection(juce::Graphics& g,
                                    juce::Rectangle<int> bounds,
                                    const juce::String& verticalTitle,
                                    bool hasPowerSquare)
{
    if (bounds.isEmpty())
        return;

    const auto rf = bounds.toFloat();
    g.setColour(Palette::borderDark);
    g.drawRect(rf, 1.2f);
    g.setColour(Palette::borderLight.withAlpha(0.38f));
    g.drawHorizontalLine(bounds.getY() + 1, rf.getX() + 1.0f, rf.getRight() - 1.0f);

    if (verticalTitle.isNotEmpty())
    {
        const float stripW = 20.0f;
        const auto strip = rf.withWidth(stripW);
        fillTexturedPlate(g, strip, Palette::stripGreen, Palette::stripGreenDark, 0.03f, 0x3311u);
        g.setColour(Palette::borderDark);
        g.drawVerticalLine(bounds.getX() + static_cast<int>(stripW), rf.getY(), rf.getBottom());

        juce::Graphics::ScopedSaveState ss(g);
        const float topOff = hasPowerSquare ? 22.0f : 6.0f;
        const auto textZone = strip.withTrimmedTop(topOff);
        const float cx = textZone.getCentreX();
        const float cy = textZone.getCentreY();
        g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, cx, cy));
        g.setColour(Palette::labelLight);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(verticalTitle,
                   static_cast<int>(cx - textZone.getHeight() * 0.5f),
                   static_cast<int>(cy - 9),
                   static_cast<int>(textZone.getHeight()), 18,
                   juce::Justification::centred);
    }
}

void CustomPanel::drawRecessedGreenWell(juce::Graphics& g,
                                        juce::Rectangle<int> bounds,
                                        std::uint32_t seed)
{
    if (bounds.isEmpty())
        return;
    const auto rf = bounds.toFloat();
    fillTexturedPlate(g, rf, Palette::wellGreenTop, Palette::wellGreenBot, 0.03f, seed);
    drawBevelGroove(g, rf, true);
}

void CustomPanel::drawPlaySubDividers(juce::Graphics& g,
                                      juce::Rectangle<int> panelPlay,
                                      int dividerX,
                                      int velTopY,
                                      int mwTopY,
                                      juce::Rectangle<int> velPocket,
                                      juce::Rectangle<int> mwPocket)
{
    g.setColour(Palette::stripGreen.withAlpha(0.90f));
    g.fillRect(dividerX, panelPlay.getY() + 2, 4, panelPlay.getHeight() - 4);
    g.fillRect(dividerX + 4, velTopY - 3, panelPlay.getRight() - dividerX - 4, 4);
    g.fillRect(dividerX + 4, mwTopY - 3, panelPlay.getRight() - dividerX - 4, 4);

    // Horizontal divider below Portamento above Range in left sub-column (y=292)
    g.fillRect(panelPlay.getX() + 2, 292, dividerX - panelPlay.getX() - 2, 3);

    for (const auto& pocket : { velPocket, mwPocket })
    {
        if (pocket.isEmpty())
            continue;
        const auto pf = pocket.toFloat();
        g.setColour(Palette::borderLight.withAlpha(0.44f));
        g.fillRoundedRectangle(pf, pf.getHeight() * 0.48f);
        g.setColour(Palette::stripGreen.withAlpha(0.60f));
        g.drawRoundedRectangle(pf, pf.getHeight() * 0.48f, 1.0f);
    }

    g.setColour(Palette::labelDark);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("VELOCITY", dividerX + 6, velTopY + 2, panelPlay.getRight() - dividerX - 14, 15, juce::Justification::centredRight);
    g.drawText("MOD WHEEL", dividerX + 6, mwTopY + 2, panelPlay.getRight() - dividerX - 14, 15, juce::Justification::centredRight);
}

void CustomPanel::drawSlantedShaperPipe(juce::Graphics& g,
                                        juce::Rectangle<int> pipeArea)
{
    const float px = static_cast<float>(pipeArea.getX());
    const float pw = static_cast<float>(pipeArea.getWidth());
    const float py = static_cast<float>(pipeArea.getY() + 22);

    juce::Path pipe;
    pipe.startNewSubPath(px, py - 14.0f);
    pipe.lineTo(px + pw, py + 6.0f);
    pipe.lineTo(px + pw, py + 60.0f);
    pipe.lineTo(px, py + 80.0f);
    pipe.closeSubPath();

    g.setColour(Palette::stripGreen);
    g.fillPath(pipe);
    g.setColour(Palette::borderDark);
    g.strokePath(pipe, juce::PathStrokeType(1.1f));
}

void CustomPanel::drawFilterDiagonalPod(juce::Graphics& g,
                                        juce::Rectangle<int> resBounds, float resDialRadius,
                                        juce::Rectangle<int> freqBounds, float freqDialRadius)
{
    const auto resCentre = resBounds.withTrimmedBottom(13).toFloat().getCentre();
    const auto freqCentre = freqBounds.withTrimmedBottom(13).toFloat().getCentre();
    drawDiagonalFilterPod(g, resCentre, resDialRadius, freqCentre, freqDialRadius);
}

void CustomPanel::drawRoutingSpineLines(juce::Graphics& g,
                                        juce::Point<int> pOscA,
                                        juce::Point<int> pAToB,
                                        juce::Point<int> pOscB,
                                        int leftX, int rightX,
                                        bool aToA, bool aToB, bool bToB)
{
    auto drawPipe = [&](float x1, float y1, float x2, float y2, bool lit)
    {
        g.setColour(lit ? Palette::stripGreenDark : Palette::borderDark.withAlpha(0.65f));
        g.drawLine(x1, y1, x2, y2, lit ? 3.5f : 2.2f);
        g.setColour(lit ? Palette::stripGreen.brighter(0.28f) : Palette::borderLight.withAlpha(0.20f));
        g.drawLine(x1, y1 - 0.9f, x2, y2 - 0.9f, 1.0f);
    };

    const float fx1 = static_cast<float>(leftX);
    const float fx2 = static_cast<float>(rightX);
    const float ya = static_cast<float>(pOscA.y);
    const float yab = static_cast<float>(pAToB.y);
    const float yb = static_cast<float>(pOscB.y);
    const float cx = static_cast<float>(pOscA.x);

    drawPipe(fx1, ya, fx2, ya, aToA);
    drawPipe(fx1 + 4.0f, ya, cx, yab - 4.0f, aToB);
    drawPipe(cx, yab, fx2, yab, aToB);
    drawPipe(fx1, yb, fx2, yb, bToB);
}

void CustomPanel::drawFilterBridgeUpArrow(juce::Graphics& g,
                                          juce::Point<int> btnCentre,
                                          int topY, int bottomY,
                                          int seamLeftX, int seamRightX,
                                          bool lit)
{
    const float cy = 0.5f * static_cast<float>(topY + bottomY);
    g.setColour(Palette::borderDark);
    g.drawHorizontalLine(static_cast<int>(cy), static_cast<float>(seamLeftX), static_cast<float>(seamRightX));

    const float bx = static_cast<float>(btnCentre.x);
    juce::Path arrowTab;
    arrowTab.startNewSubPath(bx - 14.0f, static_cast<float>(bottomY));
    arrowTab.lineTo(bx - 14.0f, static_cast<float>(topY) + 9.0f);
    arrowTab.lineTo(bx, static_cast<float>(topY) + 1.0f);
    arrowTab.lineTo(bx + 14.0f, static_cast<float>(topY) + 9.0f);
    arrowTab.lineTo(bx + 14.0f, static_cast<float>(bottomY));
    arrowTab.closeSubPath();

    g.setColour(lit ? Palette::stripGreen.brighter(0.15f) : Palette::stripGreen);
    g.fillPath(arrowTab);
    g.setColour(Palette::labelDark);
    g.strokePath(arrowTab, juce::PathStrokeType(1.0f));
}

} // namespace graintable::ui
